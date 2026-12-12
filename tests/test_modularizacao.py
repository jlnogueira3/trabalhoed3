"""Regressão da modularização do commit 4bf7a2c: estrutura, saídas e bytes.

python3 tests/test_modularizacao.py --program ./programaTrab \
    --reference /caminho/para/programa-original
Sem --reference, executa as mesmas entradas e as verificações de resultados conhecidos.
"""

import argparse
from pathlib import Path
import random
import re
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = None
REFERENCE = None
EXECUTIONS = 0


def mask_c(text):
    pattern = r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\''
    return re.sub(pattern, lambda m: ''.join('\n' if c == '\n' else ' ' for c in m[0]), text)


def definitions(text):
    return re.findall(r'^(?:static\s+)?[A-Za-z_][\w* ]*?\b(\w+)\s*\([^;{}]*\)\s*\{',
                      mask_c(text), re.M)


class ModularizacaoTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='tp3-modularizacao-')
        self.addCleanup(self.temp.cleanup)
        self.folders = [Path(self.temp.name) / 'atual']
        if REFERENCE:
            self.folders.append(Path(self.temp.name) / 'referencia')
        for folder in self.folders:
            folder.mkdir()

    def write(self, name, raw):
        for folder in self.folders:
            (folder / name).write_bytes(raw)

    def run_command(self, command):
        global EXECUTIONS
        results = []
        for program, folder in zip([PROGRAM, REFERENCE], self.folders):
            result = subprocess.run([str(program)], input=command.encode(), cwd=folder,
                                    capture_output=True, timeout=10)
            self.assertEqual(result.returncode, 0, (command, result.stderr))
            self.assertEqual(result.stderr, b'', command)
            files = {p.relative_to(folder).as_posix(): p.read_bytes()
                     for p in folder.rglob('*') if p.is_file()}
            results.append((result.returncode, result.stdout, result.stderr, files))
        if REFERENCE:
            self.assertEqual(results[0], results[1], command)
        EXECUTIONS += 1
        return results[0][1].decode()

    def network(self, vertices, edges, suffix=''):
        pops = bytearray()
        for id_ in vertices:
            name = f'POP {id_}'.encode()
            country = b'BRASIL'
            size = 21 + len(name) + len(country)
            pops += struct.pack('<ciqi2s', b'0', size, -1, id_, b'BR')
            pops += name + b'|' + country + b'|'
        self.write('p' + suffix + '.bin', struct.pack('<cqqii', b'1', -1, 25 + len(pops),
                                                    0, len(vertices)) + pops)
        edges = sorted(edges)
        raw = struct.pack('<ciiii', b'1', -1, len(edges), 0, len(edges))
        raw += b''.join(struct.pack('<ciiiic', b'0', -1, a, b, w, unit.encode())
                        for a, b, w, unit in edges)
        self.write('c' + suffix + '.bin', raw)

    def test_estrutura_das_20_funcionalidades(self):
        files = list((ROOT / 'Source/funcionalidades').glob('funcionalidade*.c'))
        self.assertEqual(len(files), 20)
        for path in files:
            with self.subTest(file=path.name):
                self.assertEqual(definitions(path.read_text()), [path.stem])

    def test_operacoes_1_a_14(self):
        self.write('c.csv', b'idPoPs,idPoPsConectado,velocidade,unidadeMedida\n'
                           b'3,1,10,G\n1,2,,\n2,3,200,M\n')
        self.write('p.csv', b'idPoPs,siglaPais,nomePoPs,nomePais\n'
                           b'3,BR,UM NOME GRANDE,BRASIL\n1, , ,\t\n2,CL,POP DOIS,CHILE\n')
        commands = [
            '1 c.csv c.bin', '2 c.bin', '3 c.bin 2\n1 idPoPs 3\n1 velocidade NULO',
            '4 c.bin 0', '4 c.bin 99',
            '7 c.bin 2\n1 idPoPs 1\n2 velocidade 15 unidadeMedida M\n'
            '1 idPoPs 2\n2 velocidade NULO unidadeMedida NULO',
            '5 c.bin 2\n1 idPoPs 3\n1 idPoPs 999', '2 c.bin',
            '6 c.bin 2\n9 1 7 "M"\n8 9 NULO NULO', '2 c.bin',
            '8 p.csv p.bin', '9 p.bin i.bin', '10 p.bin',
            '11 p.bin i.bin 3\n2 nomePais CHILE idPoPs 2\n1 nomePais NULO\n1 idPoPs 999',
            '14 p.bin i.bin 2\n1 idPoPs 3\n2 nomePoPs NULO idPoPs 7\n'
            '1 idPoPs 2\n1 nomePoPs "NOME QUE CRESCE ALEM DO ESPACO DO REGISTRO"',
            '12 p.bin i.bin 2\n1 idPoPs 7\n1 idPoPs 999',
            '13 p.bin i.bin 2\n8 "NOVO" NULO BR\n9 NULO NULO NULO',
            '11 p.bin i.bin 2\n1 nomePais NULO\n1 idPoPs 2', '10 p.bin',
        ]
        for command in commands:
            self.run_command(command + '\n')

    def test_ordenacao_com_nulos_removidos_e_sobra(self):
        self.network([3, 1, 2], [(3, 1, -1, '$'), (1, 3, 5, 'M'), (1, 2, 1, 'G')])
        # PoP 3 removido; PoP 2 tem fragmentação interna, que a ordenação deve compactar.
        raw = bytearray()
        for id_, name, country, code, extra in [(3, '', '', '$$', 0),
                                               (1, 'Z', '', '$$', 0),
                                               (2, '', 'BRASIL', 'BR', 15)]:
            size = 21 + len(name) + len(country) + extra
            raw += struct.pack('<ciqi2s', b'1' if id_ == 3 else b'0', size, -1, id_, code.encode())
            raw += name.encode() + b'|' + country.encode() + b'|' + b'$' * extra
        self.write('p.bin', struct.pack('<cqqii', b'1', 25, 25 + len(raw), 1, 2) + raw)
        removed = struct.pack('<ciiiic', b'1', -1, -1, -1, -1, b'$')
        c = self.folders[0].joinpath('c.bin').read_bytes()
        self.write('c.bin', struct.pack('<ciiii', b'1', 3, 4, 1, 3) + c[17:] + removed)
        for type_, file, fields in [(1, 'c.bin', ['idPoPs', 'idPoPsConectado', 'velocidade', 'unidadeMedida']),
                                    (2, 'p.bin', ['idPoPs', 'nomePoPs', 'nomePais', 'siglaPais'])]:
            before = self.folders[0].joinpath(file).read_bytes()
            for field in fields:
                self.run_command(f'15 {file} {type_} saida.bin 1\n1 {field}\n')
                self.assertEqual(self.folders[0].joinpath(file).read_bytes(), before)
            fields = [fields[0], fields[-1]]
            self.run_command(f'15 {file} {type_} saida.bin 2\n2 {fields[1]}\n1 {fields[0]}\n')
            self.run_command(f'15 {file} {type_} saida.bin 2\n1 {fields[0]}\n1 {fields[1]}\n')
        self.run_command('15 p.bin 2 p.bin 1\n1 idPoPs\n')
        self.assertEqual(struct.unpack_from('<cqqii', self.folders[0].joinpath('p.bin').read_bytes()),
                         (b'1', -1, 74, 0, 2))

    def test_grafo_com_resultados_conhecidos(self):
        self.network([1, 2, 4, 5], [(1, 2, 2, 'M'), (1, 4, 1, 'M'), (2, 4, 3, 'M')])
        args = 'p.bin idPoPs c.bin idPoPs'
        self.assertEqual(self.run_command(f'18 {args}\n'), 'Quantidade de ciclos: 1\n')
        self.assertEqual(self.run_command(f'19 {args} 3\n1 1 4\n2 1 4\n3 1 5\n'),
                         'Fluxo máximo entre 1 e 4: 3 Mbps\n' * 2 + 'Fluxo máximo entre 1 e 5: -1\n')
        self.assertEqual(self.run_command(f'20 {args} 2\n1 1 4 2\n2 1 4 5\n'),
                         'Comprimento do caminho entre 1 e 4 parando em 2: 5 Mbps\n'
                         'Comprimento do caminho entre 1 e 4 parando em 5: -1\n')
        self.assertEqual(self.run_command(f'16 {args}\n'),
                         '1 POP 1 BRASIL BR 2 2 M 4 1 M\n2 POP 2 BRASIL BR 4 3 M\n')
        self.assertEqual(self.run_command(f'17 {args}\n'),
                         '1 POP 1 BRASIL BR 2 2 Mbps 4 1 Mbps\n'
                         '2 POP 2 BRASIL BR 1 2 Mbps 4 3 Mbps\n'
                         '4 POP 4 BRASIL BR 1 1 Mbps 2 3 Mbps\n')

    def test_ciclos_arvore_triangulos_quadrado_com_diagonal(self):
        cases = [([1, 2, 3], [(1, 2), (2, 3)], 0),
                 ([1, 2, 3, 4, 5, 6], [(1, 2), (2, 3), (1, 3), (4, 5), (5, 6), (4, 6)], 2),
                 ([1, 2, 3, 4], [(1, 2), (2, 3), (3, 4), (1, 4), (1, 3)], 3)]
        for vertices, edges, count in cases:
            self.network(vertices, [(a, b, 1, 'G') for a, b in edges])
            self.assertEqual(self.run_command('18 p.bin idPoPs c.bin idPoPs\n'),
                             f'Quantidade de ciclos: {count}\n')

    def test_grafos_pequenos_aleatorios(self):
        rng = random.Random(11)
        for case in range(20):
            n = case % 8
            vertices = list(range(1, n + 1))
            edges = []
            for a in vertices:
                for b in vertices:
                    if a <= b and rng.random() < 0.25:
                        edges.append((a, b, rng.choice([-1, 0, 1, 301, 2147483647]),
                                      rng.choice(['M', 'G', '$'])))
            self.network(vertices, edges)
            args = 'p.bin idPoPs c.bin idPoPs'
            for option in range(16, 19):
                self.run_command(f'{option} {args}\n')
            self.run_command(f'19 {args} 4\n1 1 {n}\n2 1 {n}\n3 1 999\n4 1 1\n')
            self.run_command(f'20 {args} 3\n1 1 {n} 2\n2 1 {n} 999\n3 1 1 1\n')

    def test_csvs_do_repositorio_ordenacao_juncao_e_consultas(self):
        for name in ['PoPs.csv', 'conectaPoPs.csv']:
            self.write(name, (ROOT / 'Source' / name).read_bytes())
        commands = [
            '1 conectaPoPs.csv c.bin', '8 PoPs.csv p.bin',
            '15 c.bin 1 cs.bin 2\n2 idPoPsConectado\n1 idPoPs',
            '15 p.bin 2 ps.bin 1\n1 idPoPs',
            '16 ps.bin idPoPs cs.bin idPoPs', '17 ps.bin idPoPs cs.bin idPoPs',
            '19 ps.bin idPoPs cs.bin idPoPs 3\n1 22 29\n2 57 58\n3 40 80',
            '20 ps.bin idPoPs cs.bin idPoPs 2\n1 22 29 23\n2 57 58 40',
        ]
        for command in commands:
            self.run_command(command + '\n')

    def test_reuso_crescimento_em_blocos_e_grupo_grande(self):
        name = 'N' * 180
        pops = 'idPoPs,siglaPais,nomePoPs,nomePais\n' + ''.join(
            f'{i},BR,{name if i == 1 else "CIDADE " + str(i)},BRASIL\n'
            for i in range(150, 0, -1))
        connections = 'idPoPs,idPoPsConectado,velocidade,unidadeMedida\n' + ''.join(
            f'1,{i},{i},M\n' for i in range(150, 1, -1))
        self.write('p.csv', pops.encode())
        self.write('c.csv', connections.encode())
        commands = ['8 p.csv p.bin', '1 c.csv c.bin', '9 p.bin i.bin',
                    '11 p.bin i.bin 1\n1 nomePais BRASIL',
                    '15 p.bin 2 ps.bin 1\n1 idPoPs',
                    '15 c.bin 1 cs.bin 2\n1 idPoPs\n2 idPoPsConectado',
                    '16 ps.bin idPoPs cs.bin idPoPs', '17 ps.bin idPoPs cs.bin idPoPs',
                    '18 ps.bin idPoPs cs.bin idPoPs',
                    '19 ps.bin idPoPs cs.bin idPoPs 2\n1 2 3\n2 2 3',
                    '20 ps.bin idPoPs cs.bin idPoPs 1\n1 2 3 1',
                    '14 p.bin i.bin 1\n1 nomePais BRASIL\n1 nomePais "BRASIL COM NOME MAIOR"',
                    '12 p.bin i.bin 1\n1 nomePais "BRASIL COM NOME MAIOR"', '10 p.bin']
        for command in commands:
            self.run_command(command + '\n')
        self.assertEqual(self.folders[0].joinpath('i.bin').read_bytes(), b'1')

    def test_arquivos_vazios_erros_de_leitura_e_entrada(self):
        self.network([], [])
        args = 'p.bin idPoPs c.bin idPoPs'
        for option in range(15, 21):
            command = ('15 p.bin 2 s.bin 1\n1 idPoPs' if option == 15 else
                       f'{option} {args}' + (' 0' if option >= 19 else ''))
            self.run_command(command + '\n')
        self.network([1, 2], [(1, 2, 1, 'G')])
        for name in ['p.bin', 'c.bin']:
            good = self.folders[0].joinpath(name).read_bytes()
            for bad in [b'0', b'1', good[:-1]]:
                self.write(name, bad)
                for option in range(16, 21):
                    command = f'{option} {args}'
                    if option >= 19:
                        command += ' 1\n1 1 2' + (' 1' if option == 20 else '')
                    self.run_command(command + '\n')
            self.write(name, good)
        for command in ['15 p.bin 9 s.bin 1\n1 idPoPs', '15 p.bin 2 s.bin 1\n1 inexistente',
                        '16 p.bin errado c.bin idPoPs', '19 ' + args + ' 1\n2 1 2',
                        '20 ' + args + ' 1\n1 1 2']:
            self.run_command(command + '\n')



    def test_conversao_compartilhada_preserva_nulos_limites_e_rejeicoes(self):
        self.write('c.csv', b'idPoPs,idPoPsConectado,velocidade,unidadeMedida\n'
                           b'1,2,10,M\n2,3,20,G\n')
        self.run_command('1 c.csv c.bin\n')
        self.run_command('7 c.bin 1\n1 idPoPs 1\n2 velocidade NULO unidadeMedida NULO\n')
        self.assertEqual(self.run_command('3 c.bin 1\n1 velocidade NULO\n'),
                         '1 2 NULO NULO\n\n')
        self.run_command('7 c.bin 2\n1 idPoPs 1\n1 velocidade -2147483648\n'
                         '1 idPoPs 2\n1 velocidade 2147483647\n')
        self.assertEqual(self.run_command('3 c.bin 1\n1 velocidade 2147483648\n'),
                         'Registro inexistente.\n\n')
        self.run_command('7 c.bin 1\n1 idPoPs 1\n2 velocidade 12abc unidadeMedida MG\n')
        self.assertEqual(self.run_command('3 c.bin 1\n1 idPoPs 1\n'),
                         '1 2 -2147483648 NULO\n\n')
        self.run_command('5 c.bin 1\n1 velocidade 12abc\n')
        self.assertEqual(self.run_command('2 c.bin\n'),
                         '1 2 -2147483648 NULO\n2 3 2147483647 "G"\n')
        self.run_command('6 c.bin 1\nNULO 4 NULO NULO\n')
        self.assertEqual(self.run_command('3 c.bin 1\n2 idPoPs NULO velocidade NULO\n'),
                         'NULO 4 NULO NULO\n\n')
        self.run_command('5 c.bin 1\n2 idPoPs NULO velocidade NULO\n')
        self.run_command('6 c.bin 1\n8 9 -2147483648 M\n')
        self.run_command('4 c.bin 2\n')

    def test_csv_e_teclado_preservam_regras_especificas(self):
        # CSV de conexões sempre usou o primeiro caractere da unidade; teclado é estrito.
        self.write('c.csv', b'idPoPs,idPoPsConectado,velocidade,unidadeMedida\r\n'
                           b'1,2,10,MG\r\n2,3,  , \t\r\n\r\n')
        self.run_command('1 c.csv c.bin\n')
        self.assertEqual(self.run_command('2 c.bin\n'),
                         '1 2 10 "M"\n2 3 NULO NULO\n')
        self.assertEqual(self.run_command('6 c.bin 1\n3 4 10 MG\n'),
                         'Falha no processamento do arquivo.\n')
        self.write('p.csv', b'nomePais,idPoPs,siglaPais,nomePoPs\r\n'
                           b'BRASIL,1,BR,UM\r\n,2, , \t\r\n')
        self.run_command('8 p.csv p.bin\n')
        self.run_command('9 p.bin i.bin\n')
        self.run_command('14 p.bin i.bin 1\n1 idPoPs 1\n'
                         '4 nomePoPs A|B nomePais C|D idPoPs 12abc siglaPais BRA\n')
        self.assertEqual(self.run_command('11 p.bin i.bin 1\n1 idPoPs 1\n'),
                         '1 UM BRASIL BR\n\n')
        self.run_command('13 p.bin i.bin 2\n3 A|B BRASIL BR\n4 NOVO NULO BR\n')
        self.assertEqual(self.run_command('11 p.bin i.bin 2\n1 idPoPs 3\n1 idPoPs 4\n'),
                         'Registro inexistente.\n\n4 NOVO NULO BR\n\n')
        self.write('ruim-p.csv', b'idPoPs,nomePoPs,nomePais,siglaPais\n1,A|B,BRASIL,BR\n')
        self.assertEqual(self.run_command('8 ruim-p.csv ruim-p.bin\n'),
                         'Falha no processamento do arquivo.\n')
        self.write('ruim-c.csv', b'idPoPs,idPoPsConectado,velocidade,unidadeMedida\n'
                                b'1,2,2147483648,M\n')
        self.assertEqual(self.run_command('1 ruim-c.csv ruim-c.bin\n'),
                         'Falha no processamento do arquivo.\n')

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--program', required=True, type=Path)
    parser.add_argument('--reference', type=Path)
    args, remaining = parser.parse_known_args()
    PROGRAM = args.program.resolve(strict=True)
    REFERENCE = args.reference.resolve(strict=True) if args.reference else None
    run = unittest.main(argv=[__file__, *remaining], verbosity=2, exit=False)
    print(f'Execuções verificadas: {EXECUTIONS}; comparação com original: {bool(REFERENCE)}')
    raise SystemExit(0 if run.result.wasSuccessful() else 1)

import sys
# o atlas vira uma string C (octal): compila muito mais rapido e gasta menos memoria que um vetor de milhoes de numeros
d = open(sys.argv[1], 'rb').read()
with open(sys.argv[2], 'w') as f:
    f.write('#include <stdint.h>\nconst uint8_t atlas_data[] =\n')
    for i in range(0, len(d), 64):
        f.write('"' + ''.join('\\%03o' % b for b in d[i:i + 64]) + '"\n')
    f.write(';\nconst uint32_t atlas_size = %d;\n' % len(d))

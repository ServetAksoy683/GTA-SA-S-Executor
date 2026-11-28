import sys
src, dst = sys.argv[1], sys.argv[2]
data = open(src, 'rb').read()
with open(dst, 'w') as f:
    f.write('// otomatik uretildi (scripts/embed_dex.py)\n#pragma once\n')
    f.write('static const unsigned char kUiDex[] = {\n')
    for i in range(0, len(data), 16):
        f.write(','.join('0x%02x' % b for b in data[i:i + 16]) + ',\n')
    f.write('};\nstatic const unsigned int kUiDexLen = %d;\n' % len(data))
print('payload: %d bayt' % len(data))

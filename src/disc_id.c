/* https://musicbrainz.org/doc/Disc_ID_Calculation */
#include "disc_id.h"
#include <stdio.h>
#include <string.h>

static unsigned int rol(unsigned int v, int n) { return v << n | v >> (32 - n); }

static void sha1_block(unsigned int h[5], const unsigned char *p)
{
    unsigned int w[80], a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
    int i;
    for (i = 0; i < 16; i++)
        w[i] = (unsigned int)p[i * 4] << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3];
    for (; i < 80; i++)
        w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    for (i = 0; i < 80; i++) {
        unsigned int f = i < 20 ? (b & c) | (~b & d) : i >= 40 && i < 60 ? (b & c) | (b & d) | (c & d) : b ^ c ^ d;
        unsigned int k = i < 20 ? 0x5A827999 : i < 40 ? 0x6ED9EBA1 : i < 60 ? 0x8F1BBCDC : 0xCA62C1D6;
        unsigned int t = rol(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rol(b, 30);
        b = a;
        a = t;
    }
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
}

void disc_id(char id[DISC_ID_SIZE], int first, int last, const unsigned int offsets[100])
{
    static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._";
    unsigned int h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    char text[832 + 1]; /* 804 characters, padded to 13 blocks */
    unsigned char d[21];
    int i, n;
    memset(text, 0, sizeof(text));
    n = sprintf(text, "%02X%02X", first, last);
    for (i = 0; i < 100; i++)
        n += sprintf(text + n, "%08X", offsets[i]);
    text[n] = (char)0x80;
    text[830] = (char)(n * 8 >> 8);
    text[831] = (char)(n * 8);
    for (i = 0; i < 832; i += 64)
        sha1_block(h, (const unsigned char *)text + i);
    for (i = 0; i < 20; i++)
        d[i] = h[i / 4] >> (24 - i % 4 * 8);
    d[20] = 0;
    for (i = 0; i < 7; i++) {
        unsigned int v = d[i * 3] << 16 | d[i * 3 + 1] << 8 | d[i * 3 + 2];
        for (n = 0; n < 4; n++)
            id[i * 4 + n] = digits[v >> (18 - n * 6) & 63];
    }
    id[27] = '-';
    id[28] = 0;
}

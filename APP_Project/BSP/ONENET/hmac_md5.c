/**
 ************************************************************
 * 文件名： hmac_md5.c
 * 功能：   MD5 摘要 + HMAC-MD5（RFC 1321 / RFC 2104）
 * 用途：   OneNET 新版鉴权 version=2022-05-01 method=md5
 ************************************************************
**/

#include <string.h>
#include <stdint.h>
#include "hmac_md5.h"

/* ---------------------------------------------------------------- */
/* MD5 核心常量                                                      */
/* ---------------------------------------------------------------- */

static const uint32_t md5_K[64] = {
	0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee,
	0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
	0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be,
	0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
	0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
	0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
	0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
	0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
	0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c,
	0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
	0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
	0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
	0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
	0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
	0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
	0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
};

static const unsigned char md5_s[64] = {
	7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
	5,  9, 14, 20, 5,  9, 14, 20, 5,  9, 14, 20, 5,  9, 14, 20,
	4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
	6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
};

#define MD5_F(x, y, z)  (((x) & (y)) | ((~(x)) & (z)))
#define MD5_G(x, y, z)  (((x) & (z)) | ((y) & (~(z))))
#define MD5_H(x, y, z)  ((x) ^ (y) ^ (z))
#define MD5_I(x, y, z)  ((y) ^ ((x) | (~(z))))
#define MD5_ROTL(x, n)  (((x) << (n)) | ((x) >> (32 - (n))))

/* 对单个 64 字节分组做压缩变换 */
static void md5_transform(uint32_t state[4], const unsigned char block[64])
{
	uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
	uint32_t m[16];
	uint32_t f, g, tmp;
	int i;

	for (i = 0; i < 16; i++)
		m[i] = (uint32_t)block[i * 4 + 0] |
		       ((uint32_t)block[i * 4 + 1] << 8) |
		       ((uint32_t)block[i * 4 + 2] << 16) |
		       ((uint32_t)block[i * 4 + 3] << 24);

	for (i = 0; i < 64; i++) {
		if (i < 16) {
			f = MD5_F(b, c, d);
			g = i;
		} else if (i < 32) {
			f = MD5_G(b, c, d);
			g = (5 * i + 1) % 16;
		} else if (i < 48) {
			f = MD5_H(b, c, d);
			g = (3 * i + 5) % 16;
		} else {
			f = MD5_I(b, c, d);
			g = (7 * i) % 16;
		}

		tmp = d;
		d = c;
		c = b;
		b = b + MD5_ROTL(a + f + md5_K[i] + m[g], md5_s[i]);
		a = tmp;
	}

	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;
}

/* 一次性 MD5，输出 16 字节 */
static void md5(const unsigned char *data, size_t len, unsigned char digest[16])
{
	uint32_t state[4] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476 };
	unsigned char block[64];
	uint64_t bit_len = (uint64_t)len * 8;
	size_t i;

	/* 完整 64 字节分组 */
	while (len >= 64) {
		md5_transform(state, data);
		data += 64;
		len -= 64;
	}

	/* 剩余数据 + padding */
	memset(block, 0, sizeof(block));
	memcpy(block, data, len);
	block[len] = 0x80;

	if (len >= 56) {
		md5_transform(state, block);
		memset(block, 0, sizeof(block));
	}

	for (i = 0; i < 8; i++)
		block[56 + i] = (unsigned char)(bit_len >> (8 * i));

	md5_transform(state, block);

	/* 小端输出 */
	for (i = 0; i < 4; i++) {
		digest[4 * i + 0] = (unsigned char)(state[i] & 0xff);
		digest[4 * i + 1] = (unsigned char)((state[i] >> 8) & 0xff);
		digest[4 * i + 2] = (unsigned char)((state[i] >> 16) & 0xff);
		digest[4 * i + 3] = (unsigned char)((state[i] >> 24) & 0xff);
	}
}

/* ---------------------------------------------------------------- */
/* HMAC-MD5（RFC 2104），输出 16 字节                                 */
/* ---------------------------------------------------------------- */
void hmac_md5(
	unsigned char *key,
	int key_length,
	unsigned char *data,
	int data_length,
	unsigned char *digest
)
{
	int b = 64;                     /* MD5 分组大小 */
	unsigned char ipad = 0x36;
	unsigned char opad = 0x5c;
	unsigned char k0[64];
	unsigned char inner[64 + MAX_MESSAGE_LENGTH];
	unsigned char inner_digest[16];
	unsigned char outer[64 + 16];
	int i;

	/* 密钥规整到 64 字节 */
	memset(k0, 0, sizeof(k0));
	if (key_length > b) {
		unsigned char key_digest[16];
		md5(key, key_length, key_digest);
		memcpy(k0, key_digest, 16);
	} else {
		memcpy(k0, key, key_length);
	}

	/* 内层：md5((k0 ^ ipad) || data) */
	for (i = 0; i < b; i++)
		inner[i] = k0[i] ^ ipad;
	memcpy(inner + b, data, data_length);
	md5(inner, b + data_length, inner_digest);

	/* 外层：md5((k0 ^ opad) || inner_digest) */
	for (i = 0; i < b; i++)
		outer[i] = k0[i] ^ opad;
	memcpy(outer + b, inner_digest, 16);
	md5(outer, b + 16, digest);
}

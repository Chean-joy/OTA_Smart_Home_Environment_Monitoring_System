#ifndef _HMAC_MD5_H_
#define _HMAC_MD5_H_

//
#define MAX_MESSAGE_LENGTH		1024

void hmac_md5(
	unsigned char *key,
	int key_length,
	unsigned char *data,
	int data_length,
	unsigned char *digest
);

#endif

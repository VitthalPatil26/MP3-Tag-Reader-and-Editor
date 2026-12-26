#ifndef VIEW_H
#define VIEW_H

#include <stdio.h>

typedef struct
{
	char *filename;
	FILE *fptr;
	unsigned char header[10];
	unsigned int tag_size;
}ViewInfo;

int open_mp3_file(ViewInfo *viewInfo);
int validate_id3_header(ViewInfo *viewInfo);
unsigned int decode_synchsafe_size(unsigned char size_bytes[4]);
int read_and_display_tags(ViewInfo *viewInfo);
unsigned int decode_frame_size(unsigned char size_bytes[4]);

#endif



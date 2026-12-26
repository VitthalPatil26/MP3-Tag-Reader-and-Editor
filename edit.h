#ifndef EDIT_H
#define EDIT_H

#include <stdio.h>

typedef struct
{
	char *filename;
	char *new_value;
	char tag[5];
	FILE *fptr;
	FILE *temp_fptr;
}EditInfo;

int read_and_validate_edit_args(char *argv[], EditInfo *editInfo);
int do_editing(EditInfo *editInfo);

#endif

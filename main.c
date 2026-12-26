#include <stdio.h>
#include <string.h>
#include "types.h"
#include "view.h"
#include "edit.h"

OperationType check_operation_type(char *operation)
{
	if(strcmp(operation, "-v") == 0)
	{
		return e_view;
	}

	else if(strcmp(operation, "-e") == 0)
	{
		return e_edit;
	}

	else
	{
		return e_unsupported;
	}

}

int main(int argc, char *argv[])
{
	OperationType operation;

	if(argc < 3)
	{
		printf("ERROR: Invalid arguments\n");
		printf("View mode: ./mp3_tag_reader -v <file.mp3>\n");
		printf("Edit mode: ./mp3_tag_reader -e <file.mp3>\n");
		return 1;
	}

	operation = check_operation_type(argv[1]);

	switch(operation)
	{
		case e_view:
		{
			ViewInfo viewInfo;

			viewInfo.filename = argv[2];
			viewInfo.fptr = NULL;
			viewInfo.tag_size = 0;

			if(read_and_display_tags(&viewInfo) != 0)
			{
				printf("Failed to read mp3 tags\n");
				return 1;
			}
			break;
		}

		case e_edit:
		{
			EditInfo editInfo;

			if(argc != 5)
			{
				printf("Usage: ./mp3_tag_reader -e <option> <value> <file,mp3>\n");
				return 1;
			}
			
			if(read_and_validate_edit_args(argv, &editInfo) != 0)
			{
				return 1;
			}

			if(do_editing(&editInfo) != 0)
			{
				printf("Failed to edit MP3 tags\n");
				return 1;
			}
			
			break;
		}

		default: 
		{
			printf("ERROR: Unsupported operation\n");
			printf("Use -v for viewing or -e for editing\n");
			return 1;
		}

	}

	return 0;

}

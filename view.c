#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "view.h"
#include "common.h"

int open_mp3_file(ViewInfo *viewInfo)
{
    viewInfo->fptr = fopen(viewInfo->filename, "rb");

    if (viewInfo->fptr == NULL)
    {
        perror("Error opening MP3 file");
        return 1;
    }

    if (fread(viewInfo->header, 1, ID3_HEADER_SIZE,
              viewInfo->fptr) != ID3_HEADER_SIZE)
    {
        printf("ERROR: Unable to read ID3 header\n");
        fclose(viewInfo->fptr);
        viewInfo->fptr = NULL;
        return 1;
    }

    return 0;
}

int validate_id3_header(ViewInfo *viewInfo)
{
    if (viewInfo->header[0] != 'I' ||
        viewInfo->header[1] != 'D' ||
        viewInfo->header[2] != '3')
    {
        printf("ERROR: Invalid ID3 header\n");
        return 1;
    }

    if (viewInfo->header[3] != 3 ||
        viewInfo->header[4] != 0)
    {
        printf("ERROR: Only ID3v2.3.0 is supported\n");
        return 1;
    }

    return 0;
}

unsigned int decode_synchsafe_size(unsigned char size_bytes[4])
{
    return ((unsigned int)size_bytes[0] << 21) |
           ((unsigned int)size_bytes[1] << 14) |
           ((unsigned int)size_bytes[2] << 7) |
           (unsigned int)size_bytes[3];
}

unsigned int decode_frame_size(unsigned char size_bytes[4])
{
    return ((unsigned int)size_bytes[0] << 24) |
           ((unsigned int)size_bytes[1] << 16) |
           ((unsigned int)size_bytes[2] << 8) |
           (unsigned int)size_bytes[3];
}

static const char *get_tag_name(const char *frame_id)
{
    if (strcmp(frame_id, "TIT2") == 0)
        return "Title";

    if (strcmp(frame_id, "TPE1") == 0)
        return "Artist";

    if (strcmp(frame_id, "TALB") == 0)
        return "Album";

    if (strcmp(frame_id, "TYER") == 0)
        return "Year";

    if (strcmp(frame_id, "TCON") == 0)
        return "Genre";

    if (strcmp(frame_id, "TCOM") == 0)
        return "Composer";

    return NULL;
}

static int read_frame_data(ViewInfo *viewInfo, const char *frame_id, unsigned int frame_size)
{
    unsigned char encoding;
    char *data;
    size_t text_size;
    const char *tag_name;

    tag_name = get_tag_name(frame_id);

    /* Skip frames that are not required */
    if (tag_name == NULL)
    {
        for (unsigned int i = 0; i < frame_size; i++)
        {
            if (fgetc(viewInfo->fptr) == EOF)
            {
                return 1;
            }
        }

        return 0;
    }

    if (frame_size == 0)
    {
        printf("%s: (empty)\n", tag_name);
        return 0;
    }

    if (fread(&encoding, 1, 1, viewInfo->fptr) != 1)
    {
        printf("ERROR: Unable to read frame encoding\n");
        return 1;
    }

    if (encoding != 0)
    {
        printf("%s: Unsupported text encoding (%u)\n",
               tag_name, (unsigned int)encoding);

        for (unsigned int i = 1; i < frame_size; i++)
        {
            if (fgetc(viewInfo->fptr) == EOF)
            {
                return 1;
            }
        }

        return 0;
    }

    text_size = frame_size - 1;

    data = malloc(text_size + 1);

    if (data == NULL)
    {
        printf("ERROR: Memory allocation failed\n");
        return 1;
    }

    if (fread(data, 1, text_size, viewInfo->fptr) != text_size)
    {
        printf("ERROR: Unable to read frame text\n");
        free(data);
        return 1;
    }

    data[text_size] = '\0';

    while (text_size > 0 && data[text_size - 1] == '\0')
    {
        data[--text_size] = '\0';
    }

    printf("%s: %s\n", tag_name, data);

    free(data);

    return 0;
}

int read_and_display_tags(ViewInfo *viewInfo)
{
    unsigned char size_bytes[4];
    unsigned int remaining;

    if (open_mp3_file(viewInfo) != 0)
    {
        return 1;
    }

    if (validate_id3_header(viewInfo) != 0)
    {
        fclose(viewInfo->fptr);
        viewInfo->fptr = NULL;
        return 1;
    }

    /*
     * Validate the four synchsafe tag-size bytes.
     */
    for (int i = 0; i < 4; i++)
    {
        size_bytes[i] = viewInfo->header[6 + i];

        if (size_bytes[i] & 0x80)
        {
            printf("ERROR: Invalid synchsafe tag size\n");
            fclose(viewInfo->fptr);
            viewInfo->fptr = NULL;
            return 1;
        }
    }

    viewInfo->tag_size = decode_synchsafe_size(size_bytes);

    printf("\nMP3 Tag Information\n");
    printf("-------------------\n");
    printf("ID3 Version: 2.3.0\n");
    printf("Tag size: %u bytes\n\n", viewInfo->tag_size);

    /*
     * Extended headers are not supported in this version.
     */
    if (viewInfo->header[5] & 0x40)
    {
        printf("ERROR: Extended ID3 headers are not supported\n");
        fclose(viewInfo->fptr);
        viewInfo->fptr = NULL;
        return 1;
    }

    remaining = viewInfo->tag_size;

    while (remaining >= ID3_FRAME_HEADER_SIZE)
    {
        unsigned char frame_header[ID3_FRAME_HEADER_SIZE];
        char frame_id[5];
        unsigned int frame_size;

        if (fread(frame_header, 1, ID3_FRAME_HEADER_SIZE,
                  viewInfo->fptr) != ID3_FRAME_HEADER_SIZE)
        {
            printf("ERROR: Unable to read frame header\n");
            fclose(viewInfo->fptr);
            viewInfo->fptr = NULL;
            return 1;
        }

        remaining -= ID3_FRAME_HEADER_SIZE;

        /*
         * A zero byte at the start of a frame indicates padding.
         */
        if (frame_header[0] == 0)
        {
            break;
        }

        for (int i = 0; i < 4; i++)
        {
            frame_id[i] = (char)frame_header[i];
        }

        frame_id[4] = '\0';

        /*
         * Decode the frame data size.
         */
        size_bytes[0] = frame_header[4];
        size_bytes[1] = frame_header[5];
        size_bytes[2] = frame_header[6];
        size_bytes[3] = frame_header[7];

        frame_size = decode_frame_size(size_bytes);

        if (frame_size > remaining)
        {
            printf("ERROR: Invalid frame size for %s\n", frame_id);
            fclose(viewInfo->fptr);
            viewInfo->fptr = NULL;
            return 1;
        }

        /*
         * Skip the two frame-flag bytes.
         
        if (fseek(viewInfo->fptr, 2, SEEK_CUR) != 0)
        {
            printf("ERROR: Unable to skip frame flags\n");
            fclose(viewInfo->fptr);
            viewInfo->fptr = NULL;
            return 1;
        }
	*/

        if (read_frame_data(viewInfo, frame_id, frame_size) != 0)
        {
            printf("ERROR: Unable to read frame data\n");
            fclose(viewInfo->fptr);
            viewInfo->fptr = NULL;
            return 1;
        }

        remaining -= frame_size;
    }

    fclose(viewInfo->fptr);
    viewInfo->fptr = NULL;

    return 0;
}

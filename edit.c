#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "edit.h"
#include "common.h"

#define MAX_TAG_SIZE 0x0FFFFFFF

static unsigned int decode_size(const unsigned char bytes[4])
{
    return ((unsigned int)bytes[0] << 24) |
           ((unsigned int)bytes[1] << 16) |
           ((unsigned int)bytes[2] << 8) |
           (unsigned int)bytes[3];
}

static void encode_size(unsigned char bytes[4], unsigned int size)
{
    bytes[0] = (unsigned char)(size >> 24);
    bytes[1] = (unsigned char)(size >> 16);
    bytes[2] = (unsigned char)(size >> 8);
    bytes[3] = (unsigned char)size;
}

static unsigned int decode_tag_size(const unsigned char bytes[4])
{
    return ((unsigned int)(bytes[0] & 0x7F) << 21) |
           ((unsigned int)(bytes[1] & 0x7F) << 14) |
           ((unsigned int)(bytes[2] & 0x7F) << 7) |
           (unsigned int)(bytes[3] & 0x7F);
}

static void encode_tag_size(unsigned char bytes[4], unsigned int size)
{
    bytes[0] = (unsigned char)((size >> 21) & 0x7F);
    bytes[1] = (unsigned char)((size >> 14) & 0x7F);
    bytes[2] = (unsigned char)((size >> 7) & 0x7F);
    bytes[3] = (unsigned char)(size & 0x7F);
}

static int copy_bytes(FILE *src, FILE *dest, unsigned int count)
{
    unsigned char buffer[4096];

    while (count > 0)
    {
        size_t chunk = count > sizeof(buffer) ?
                       sizeof(buffer) : count;

        if (fread(buffer, 1, chunk, src) != chunk)
            return 1;

        if (fwrite(buffer, 1, chunk, dest) != chunk)
            return 1;

        count -= (unsigned int)chunk;
    }

    return 0;
}

int read_and_validate_edit_args(char *argv[], EditInfo *editInfo)
{
    editInfo->new_value = argv[3];
    editInfo->filename = argv[4];

    if (strcmp(argv[2], "-t") == 0)
        strcpy(editInfo->tag, "TIT2");
    else if (strcmp(argv[2], "-a") == 0)
        strcpy(editInfo->tag, "TPE1");
    else if (strcmp(argv[2], "-A") == 0)
        strcpy(editInfo->tag, "TALB");
    else if (strcmp(argv[2], "-y") == 0)
        strcpy(editInfo->tag, "TYER");
    else if (strcmp(argv[2], "-g") == 0)
        strcpy(editInfo->tag, "TCON");
    else if (strcmp(argv[2], "-c") == 0)
        strcpy(editInfo->tag, "TCOM");
    else
    {
        printf("ERROR: Invalid tag option: %s\n", argv[2]);
        return 1;
    }

    return 0;
}

int do_editing(EditInfo *editInfo)
{
    unsigned char header[ID3_HEADER_SIZE];
    unsigned char frame_header[ID3_FRAME_HEADER_SIZE];
    unsigned char *frame_data = NULL;

    unsigned int tag_size;
    unsigned int remaining;
    unsigned int frame_size;
    unsigned int new_frame_size;
    unsigned int new_tag_size;

    unsigned int old_frame_size = 0;
    unsigned int padding_size = 0;

    size_t new_text_len;
    int found = 0;
    int result = 1;

    char *temp_filename = NULL;

    editInfo->fptr = NULL;
    editInfo->temp_fptr = NULL;

    temp_filename = malloc(strlen(editInfo->filename) + 5);
    if (temp_filename == NULL)
    {
        printf("ERROR: Memory allocation failed\n");
        return 1;
    }

    sprintf(temp_filename, "%s.tmp", editInfo->filename);

    editInfo->fptr = fopen(editInfo->filename, "rb");
    if (editInfo->fptr == NULL)
    {
        perror("Unable to open MP3 file");
        goto cleanup;
    }

    editInfo->temp_fptr = fopen(temp_filename, "wb");
    if (editInfo->temp_fptr == NULL)
    {
        perror("Unable to create temporary file");
        goto cleanup;
    }

    if (fread(header, 1, ID3_HEADER_SIZE, editInfo->fptr)
        != ID3_HEADER_SIZE)
    {
        printf("ERROR: Unable to read ID3 header\n");
        goto cleanup;
    }

    if (memcmp(header, "ID3", 3) != 0 ||
        header[3] != 3 || header[4] != 0)
    {
        printf("ERROR: Only ID3v2.3.0 files are supported\n");
        goto cleanup;
    }

    if (header[5] & 0x40)
    {
        printf("ERROR: Extended ID3 headers are not supported\n");
        goto cleanup;
    }

    tag_size = decode_tag_size(&header[6]);

    if (tag_size > MAX_TAG_SIZE)
    {
        printf("ERROR: Invalid ID3 tag size\n");
        goto cleanup;
    }

    remaining = tag_size;
    new_tag_size = tag_size;

    /* Reserve space for the ID3 header. */
    if (fwrite(header, 1, ID3_HEADER_SIZE, editInfo->temp_fptr)
        != ID3_HEADER_SIZE)
        goto cleanup;

    while (remaining >= ID3_FRAME_HEADER_SIZE)
    {
        if (fread(frame_header, 1, ID3_FRAME_HEADER_SIZE,
                  editInfo->fptr) != ID3_FRAME_HEADER_SIZE)
        {
            printf("ERROR: Unable to read frame header\n");
            goto cleanup;
        }

        remaining -= ID3_FRAME_HEADER_SIZE;

        /* Padding starts when the frame ID begins with zero. */
        if (frame_header[0] == 0)
        {
            if (fwrite(frame_header, 1, ID3_FRAME_HEADER_SIZE,
                       editInfo->temp_fptr) != ID3_FRAME_HEADER_SIZE)
                goto cleanup;

            padding_size = remaining;

            if (copy_bytes(editInfo->fptr, editInfo->temp_fptr,
                           padding_size) != 0)
            {
                printf("ERROR: Unable to copy ID3 padding\n");
                goto cleanup;
            }

            remaining = 0;
            break;
        }

        frame_size = decode_size(&frame_header[4]);

        if (frame_size > remaining)
        {
            printf("ERROR: Invalid frame size\n");
            goto cleanup;
        }

        frame_data = malloc(frame_size == 0 ? 1 : frame_size);

        if (frame_data == NULL)
        {
            printf("ERROR: Memory allocation failed\n");
            goto cleanup;
        }

        if (fread(frame_data, 1, frame_size, editInfo->fptr)
            != frame_size)
        {
            printf("ERROR: Unable to read frame data\n");
            goto cleanup;
        }

        remaining -= frame_size;

        if (memcmp(frame_header, editInfo->tag, 4) == 0)
        {
            if (found)
            {
                printf("ERROR: Duplicate target frames found\n");
                goto cleanup;
            }

            if (frame_size == 0 || frame_header[9] & 0xE0)
            {
                printf("ERROR: Unsupported target frame format\n");
                goto cleanup;
            }

            if (frame_data[0] != 0)
            {
                printf("ERROR: Only ISO-8859-1/ASCII text frames are supported\n");
                goto cleanup;
            }

            new_text_len = strlen(editInfo->new_value);

            if (new_text_len > MAX_TAG_SIZE - 1)
            {
                printf("ERROR: New value is too large\n");
                goto cleanup;
            }

            new_frame_size = (unsigned int)new_text_len + 1;

            if (new_frame_size > MAX_TAG_SIZE ||
                tag_size - frame_size > MAX_TAG_SIZE - new_frame_size)
            {
                printf("ERROR: Updated tag is too large\n");
                goto cleanup;
            }

            old_frame_size = frame_size;
            new_tag_size = tag_size - old_frame_size + new_frame_size;

            /* Write frame ID. */
            if (fwrite(frame_header, 1, 4, editInfo->temp_fptr) != 4)
                goto cleanup;

            /* Write updated frame size. */
            encode_size(&frame_header[4], new_frame_size);

            if (fwrite(&frame_header[4], 1, 4,
                       editInfo->temp_fptr) != 4)
                goto cleanup;

            /* Preserve original frame flags. */
            if (fwrite(&frame_header[8], 1, 2,
                       editInfo->temp_fptr) != 2)
                goto cleanup;

            /* Encoding byte: 0 means ISO-8859-1. */
            if (fputc(0, editInfo->temp_fptr) == EOF)
                goto cleanup;

            if (fwrite(editInfo->new_value, 1, new_text_len,
                       editInfo->temp_fptr) != new_text_len)
                goto cleanup;

            found = 1;
        }
        else
        {
            /* Preserve every other frame unchanged. */
            if (fwrite(frame_header, 1, ID3_FRAME_HEADER_SIZE,
                       editInfo->temp_fptr) != ID3_FRAME_HEADER_SIZE ||
                fwrite(frame_data, 1, frame_size,
                       editInfo->temp_fptr) != frame_size)
                goto cleanup;
        }

        free(frame_data);
        frame_data = NULL;
    }

    /* Copy any remaining padding bytes (fewer than 10). */
    if (remaining > 0)
    {
        if (copy_bytes(editInfo->fptr, editInfo->temp_fptr,
                       remaining) != 0)
        {
            printf("ERROR: Unable to copy remaining padding\n");
            goto cleanup;
        }

        remaining = 0;
    }

    if (!found)
    {
        printf("ERROR: Requested tag %.4s was not found\n",
               editInfo->tag);
        goto cleanup;
    }

    /* Update the overall ID3 tag size. */
    encode_tag_size(&header[6], new_tag_size);

    if (fseek(editInfo->temp_fptr, 0, SEEK_SET) != 0 ||
        fwrite(header, 1, ID3_HEADER_SIZE,
               editInfo->temp_fptr) != ID3_HEADER_SIZE)
        goto cleanup;

    /* Copy audio data from its original position. */
    if (fseek(editInfo->fptr,
              ID3_HEADER_SIZE + (long)tag_size, SEEK_SET) != 0)
        goto cleanup;

    if (fseek(editInfo->temp_fptr, 0, SEEK_END) != 0)
        goto cleanup;

    {
        unsigned char buffer[4096];
        size_t count;

        while ((count = fread(buffer, 1, sizeof(buffer),
                              editInfo->fptr)) > 0)
        {
            if (fwrite(buffer, 1, count,
                       editInfo->temp_fptr) != count)
                goto cleanup;
        }

        if (ferror(editInfo->fptr))
            goto cleanup;
    }

    if (fflush(editInfo->temp_fptr) != 0)
        goto cleanup;

    result = 0;

cleanup:

    free(frame_data);

    if (editInfo->fptr != NULL)
    {
        fclose(editInfo->fptr);
        editInfo->fptr = NULL;
    }

    if (editInfo->temp_fptr != NULL)
    {
        if (fclose(editInfo->temp_fptr) != 0)
            result = 1;

        editInfo->temp_fptr = NULL;
    }

    if (result == 0)
    {
        if (rename(temp_filename, editInfo->filename) != 0)
        {
            perror("Unable to replace MP3 file");
            remove(temp_filename);
            result = 1;
        }
        else
        {
            printf("MP3 tag updated successfully\n");
        }
    }
    else
    {
        remove(temp_filename);
    }

    free(temp_filename);

    return result;
}

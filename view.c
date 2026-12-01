#include <stdio.h>
#include <string.h>
#include "view.h"
#include "types.h"

/* Print the text part of a text frame (data[0] is the encoding byte) */
static void print_text(const unsigned char *data, unsigned int len)
{
    unsigned int i;
    unsigned char enc;

    if (len < 1)
        return;

    enc = data[0];
    i = 1;

    if (enc == ENC_ISO_8859_1 || enc > 3)
    {
        for (; i < len && data[i] != '\0'; i++)
            putchar(data[i]);
    }
    else if (enc == 3) /* UTF-8 */
    {
        for (; i < len && data[i] != '\0'; i++)
            putchar(data[i]);
    }
    else /* UTF-16 (with or without BOM): print the ASCII range */
    {
        int little = 0;

        if (i + 1 < len && data[i] == 0xFF && data[i + 1] == 0xFE)
        {
            little = 1;
            i += 2;
        }
        else if (i + 1 < len && data[i] == 0xFE && data[i + 1] == 0xFF)
        {
            i += 2;
        }

        for (; i + 1 < len; i += 2)
        {
            unsigned char lo = little ? data[i] : data[i + 1];
            unsigned char hi = little ? data[i + 1] : data[i];

            if (lo == '\0' && hi == '\0')
                break;
            putchar(hi == 0 ? lo : '?');
        }
    }
}

/* COMM frame: encoding(1) + language(3) + short description + text */
static void print_comment(const unsigned char *data, unsigned int len)
{
    unsigned int i;

    if (len < 5)
        return;

    /* skip encoding + language, then skip the short description */
    i = 4;
    while (i < len && data[i] != '\0')
        i++;
    i++;

    if (i < len)
    {
        for (; i < len && data[i] != '\0'; i++)
            putchar(data[i]);
    }
}

/* APIC frame: encoding, mime\0, picture type, description\0, image data */
static void print_image(const unsigned char *data, unsigned int len,
                        unsigned int frame_length)
{
    unsigned int i = 1;
    unsigned int mime_start, desc_start;

    mime_start = i;
    while (i < len && data[i] != '\0')
        i++;

    printf("Image type  : %.*s\n", (int)(i - mime_start), data + mime_start);
    i++;

    if (i < len)
        printf("Picture type: %u\n", data[i]);
    i++;

    desc_start = i;
    while (i < len && data[i] != '\0')
        i++;

    if (i > desc_start)
        printf("Image path  : %.*s\n", (int)(i - desc_start), data + desc_start);

    printf("Image size  : %u bytes (frame)\n", frame_length);
}

void view_tag(MP3Info *mp3)
{
    char header[4];
    unsigned char version[2];
    unsigned char flags;
    unsigned char tag_size[4];

    char frame_id[5];
    unsigned char frame_size[4];
    unsigned char frame_flags[2];

    unsigned char data[FRAME_BUFFER_SIZE];

    unsigned long size;
    unsigned long used = 0;
    unsigned int frame_length, read_len;
    int i;

    mp3->fptr_mp3 = fopen(mp3->filename, "rb");

    if (mp3->fptr_mp3 == NULL)
    {
        printf("ERROR: Unable to open MP3 file\n");
        return;
    }

    printf("MP3 file opened successfully\n");

    if (fread(header, 1, 3, mp3->fptr_mp3) != 3)
    {
        printf("ERROR: Unable to read ID3 header\n");
        fclose(mp3->fptr_mp3);
        return;
    }

    header[3] = '\0';

    if (strcmp(header, "ID3") != 0)
    {
        printf("ERROR: ID3 tag not found\n");
        fclose(mp3->fptr_mp3);
        return;
    }

    printf("ID3 tag found\n");

    if (fread(version, 1, 2, mp3->fptr_mp3) != 2)
    {
        printf("ERROR: Unable to read version\n");
        fclose(mp3->fptr_mp3);
        return;
    }

    if (version[0] == 3 && version[1] == 0)
    {
        printf("ID3 version : 2.3\n");
    }
    else
    {
        printf("ERROR: Unsupported ID3 version\n");
        fclose(mp3->fptr_mp3);
        return;
    }

    if (fread(&flags, 1, 1, mp3->fptr_mp3) != 1 ||
        fread(tag_size, 1, 4, mp3->fptr_mp3) != 4)
    {
        printf("ERROR: Unable to read tag header\n");
        fclose(mp3->fptr_mp3);
        return;
    }

    /* Tag size is "syncsafe": 7 bits per byte */
    size = ((unsigned long)tag_size[0] << 21) |
           ((unsigned long)tag_size[1] << 14) |
           ((unsigned long)tag_size[2] << 7)  |
            (unsigned long)tag_size[3];

    printf("Tag size    : %lu bytes\n", size);
    printf("\n----------- MP3 DETAILS -----------\n");

    /* Read frames, but never go past the end of the tag */
    while (used + ID3_FRAME_HEADER_SIZE <= size)
    {
        if (fread(frame_id, 1, 4, mp3->fptr_mp3) != 4)
            break;

        frame_id[4] = '\0';

        /* Padding (zero bytes) means no more frames */
        if (frame_id[0] == '\0')
            break;

        /* Frame ID must be A-Z or 0-9 */
        for (i = 0; i < 4; i++)
        {
            if (!((frame_id[i] >= 'A' && frame_id[i] <= 'Z') ||
                  (frame_id[i] >= '0' && frame_id[i] <= '9')))
            {
                printf("ERROR: Corrupt frame found\n");
                goto done;
            }
        }

        if (fread(frame_size, 1, 4, mp3->fptr_mp3) != 4 ||
            fread(frame_flags, 1, 2, mp3->fptr_mp3) != 2)
            break;

        /* ID3v2.3 frame size is plain big endian */
        frame_length = ((unsigned int)frame_size[0] << 24) |
                       ((unsigned int)frame_size[1] << 16) |
                       ((unsigned int)frame_size[2] << 8)  |
                        (unsigned int)frame_size[3];

        used += ID3_FRAME_HEADER_SIZE + (unsigned long)frame_length;

        if (used > size)
        {
            printf("ERROR: Frame %s goes beyond tag size\n", frame_id);
            break;
        }

        if (frame_length == 0)
            continue;

        /* Read as much as fits in the buffer, skip the rest (e.g. big images) */
        read_len = frame_length < sizeof(data) ? frame_length : sizeof(data);

        if (fread(data, 1, read_len, mp3->fptr_mp3) != read_len)
            break;

        if (frame_length > read_len)
            fseek(mp3->fptr_mp3, (long)(frame_length - read_len), SEEK_CUR);

        if (strcmp(frame_id, "TIT2") == 0)
        {
            printf("Title       : ");
            print_text(data, read_len);
            printf("\n");
        }
        else if (strcmp(frame_id, "TPE1") == 0)
        {
            printf("Artist      : ");
            print_text(data, read_len);
            printf("\n");
        }
        else if (strcmp(frame_id, "TALB") == 0)
        {
            printf("Album       : ");
            print_text(data, read_len);
            printf("\n");
        }
        else if (strcmp(frame_id, "TYER") == 0)
        {
            printf("Year        : ");
            print_text(data, read_len);
            printf("\n");
        }
        else if (strcmp(frame_id, "TCON") == 0)
        {
            printf("Genre       : ");
            print_text(data, read_len);
            printf("\n");
        }
        else if (strcmp(frame_id, "COMM") == 0)
        {
            printf("Comment     : ");
            print_comment(data, read_len);
            printf("\n");
        }
        else if (strcmp(frame_id, "APIC") == 0)
        {
            print_image(data, read_len, frame_length);
        }
    }

done:
    printf("-----------------------------------\n");

    fclose(mp3->fptr_mp3);
}
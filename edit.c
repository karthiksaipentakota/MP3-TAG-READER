#include <stdio.h>
#include <string.h>
#include "edit.h"
#include "types.h"

void edit_tag(EditInfo *edit)
{
    char header[4];
    unsigned char version[2];
    unsigned char flags;
    unsigned char tag_size[4];

    char frame_id[5];
    unsigned char frame_size[4];
    unsigned char encoding;

    unsigned long size;
    unsigned long used = 0;
    unsigned int frame_length;
    unsigned int i;

    edit->fptr_mp3 = fopen(edit->filename, "r+b");

    if (edit->fptr_mp3 == NULL)
    {
        printf("ERROR: Unable to open MP3 file\n");
        return;
    }

    /* Check ID3 */
    if (fread(header, 1, 3, edit->fptr_mp3) != 3)
    {
        printf("ERROR: Unable to read ID3 header\n");
        fclose(edit->fptr_mp3);
        return;
    }

    header[3] = '\0';

    if (strcmp(header, "ID3") != 0)
    {
        printf("ERROR: ID3 tag not found\n");
        fclose(edit->fptr_mp3);
        return;
    }

    /* Check version */
    if (fread(version, 1, 2, edit->fptr_mp3) != 2 ||
        version[0] != 3 || version[1] != 0)
    {
        printf("ERROR: Only ID3v2.3 is supported\n");
        fclose(edit->fptr_mp3);
        return;
    }

    /* Read flags and tag size (syncsafe) */
    if (fread(&flags, 1, 1, edit->fptr_mp3) != 1 ||
        fread(tag_size, 1, 4, edit->fptr_mp3) != 4)
    {
        printf("ERROR: Unable to read tag header\n");
        fclose(edit->fptr_mp3);
        return;
    }

    size = ((unsigned long)tag_size[0] << 21) |
           ((unsigned long)tag_size[1] << 14) |
           ((unsigned long)tag_size[2] << 7)  |
            (unsigned long)tag_size[3];

    /* Read frames, but never go past the end of the tag */
    while (used + ID3_FRAME_HEADER_SIZE <= size)
    {
        if (fread(frame_id, 1, 4, edit->fptr_mp3) != 4)
            break;

        frame_id[4] = '\0';

        if (frame_id[0] == '\0')
            break;

        if (fread(frame_size, 1, 4, edit->fptr_mp3) != 4)
            break;

        frame_length = ((unsigned int)frame_size[0] << 24) |
                       ((unsigned int)frame_size[1] << 16) |
                       ((unsigned int)frame_size[2] << 8)  |
                        (unsigned int)frame_size[3];

        used += ID3_FRAME_HEADER_SIZE + (unsigned long)frame_length;

        if (used > size)
            break;

        /* Skip frame flags */
        fseek(edit->fptr_mp3, 2, SEEK_CUR);

        if (strcmp(frame_id, edit->tag) == 0)
        {
            unsigned int old_text_size;
            unsigned int new_text_size = (unsigned int)strlen(edit->new_value);

            if (frame_length < 1)
            {
                printf("ERROR: Frame is empty\n");
                fclose(edit->fptr_mp3);
                return;
            }

            old_text_size = frame_length - 1;

            if (new_text_size > old_text_size)
            {
                printf("ERROR: New value is too long\n");
                printf("Old size : %u\n", old_text_size);
                printf("New size : %u\n", new_text_size);
                fclose(edit->fptr_mp3);
                return;
            }

            /* First byte is the text encoding */
            if (fread(&encoding, 1, 1, edit->fptr_mp3) != 1)
            {
                printf("ERROR: Unable to read frame\n");
                fclose(edit->fptr_mp3);
                return;
            }

            /* Writing plain text into a UTF-16 frame would corrupt it */
            if (encoding != ENC_ISO_8859_1 && encoding != 3)
            {
                printf("ERROR: Frame uses UTF-16 encoding, cannot edit\n");
                fclose(edit->fptr_mp3);
                return;
            }

            /* fseek is needed when switching from reading to writing */
            fseek(edit->fptr_mp3, 0, SEEK_CUR);

            if (fwrite(edit->new_value, 1, new_text_size, edit->fptr_mp3)
                != new_text_size)
            {
                printf("ERROR: Unable to write to file\n");
                fclose(edit->fptr_mp3);
                return;
            }

            /* Clear the rest of the old text */
            for (i = new_text_size; i < old_text_size; i++)
                fputc('\0', edit->fptr_mp3);

            printf("%s tag modified successfully\n", edit->tag);

            fclose(edit->fptr_mp3);
            return;
        }

        /* Move to next frame */
        fseek(edit->fptr_mp3, (long)frame_length, SEEK_CUR);
    }

    printf("ERROR: Tag not found\n");

    fclose(edit->fptr_mp3);
}
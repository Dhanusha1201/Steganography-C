#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"
#include "common.h"

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // argv[2] -> .BMP
    //   yes -> store in structure
    //   No  -> return e_failure
    if (argv[2] != NULL && strstr(argv[2], ".bmp") != NULL)
    {
        decInfo->stego_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    
    if (argv[3] != NULL)
    {
        strcpy(decInfo->output_fname, argv[3]);
    }
    else
    {
        strcpy(decInfo->output_fname, "decoded");
    }

    return e_success;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");

    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        return e_failure;
    }

    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    return e_success;
}

char decode_byte_from_lsb(char *image_buffer)
{
    // Extract 1 bit from each of the 8 bytes
    char data = 0;
    for (int i = 0; i < 8; i++)
    {
        data = (data << 1) | (image_buffer[i] & 1);
    }
    return data;
}

Status decode_data_from_image(char *data, int size, FILE *fptr_stego_image)
{
    // Read 8 bytes from image -> decode 1 byte data
    char buffer[8];

    for (int i = 0; i < size; i++)
    {
        if (fread(buffer, 8, 1, fptr_stego_image) != 1)
        {
            return e_failure;
        }
        data[i] = decode_byte_from_lsb(buffer);
    }
    return e_success;
}

Status decode_size_of_MS(DecodeInfo *decInfo)
{
    char size_buf[4];

    if (decode_data_from_image(size_buf, 4,
                               decInfo->fptr_stego_image) != e_success)
    {
        return e_failure;
    }

    decInfo->magic_size = 0;

   for (int i = 0; i < 4; i++)
{
    decInfo->magic_size = (decInfo->magic_size << 8) |
                          (unsigned char)size_buf[i];
}

    return e_success;
}
Status decode_magic_string(DecodeInfo *decInfo)
{
    int magic_len = decInfo->magic_size;
    char buf[magic_len + 1];
    char image_buffer[32];

    for (int i = 0; i < magic_len; i++)
    {
        if (fread(image_buffer, 1, 32, decInfo->fptr_stego_image) != 32)
        {
            return e_failure;
        }

        buf[i] = 0;

        for (int j = 0; j < 32; j++)
        {
            buf[i] = (buf[i] << 1) | (image_buffer[j] & 1);
        }
    }

    buf[magic_len] = '\0';

    if (strcmp(buf, MAGIC_STRING) == 0)
    {
        return e_success;
    }

    return e_failure;
}
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char size_buf[4];

    if (decode_data_from_image(size_buf, 4,
                               decInfo->fptr_stego_image) != e_success)
    {
        return e_failure;
    }

    decInfo->extn_size = 0;

    for (int i = 0; i < 4; i++)
    {
        decInfo->extn_size = (decInfo->extn_size << 8) |
                             (unsigned char)size_buf[i];
    }

    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char image_buffer[32];

    for (int i = 0; i < decInfo->extn_size; i++)
    {
        if (fread(image_buffer, 1, 32,
                  decInfo->fptr_stego_image) != 32)
        {
            return e_failure;
        }

        decInfo->extn_secret_file[i] = 0;

        for (int j = 0; j < 32; j++)
        {
            decInfo->extn_secret_file[i] =
                (decInfo->extn_secret_file[i] << 1) |
                (image_buffer[j] & 1);
        }
    }

    decInfo->extn_secret_file[decInfo->extn_size] = '\0';

    return e_success;
}
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char size_buf[4];

    if (decode_data_from_image(size_buf, 4,
                               decInfo->fptr_stego_image) != e_success)
    {
        return e_failure;
    }

    decInfo->size_secret_file = 0;

    for (int i = 0; i < 4; i++)
    {
        decInfo->size_secret_file =
            (decInfo->size_secret_file << 8) |
            (unsigned char)size_buf[i];
    }

    return e_success;
}
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    if (strchr(decInfo->output_fname, '.') == NULL)
    {
        strcat(decInfo->output_fname, decInfo->extn_secret_file);
    }

    decInfo->fptr_output = fopen(decInfo->output_fname, "w");

    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        return e_failure;
    }

    char image_buffer[32];
    char ch;

    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        if (fread(image_buffer, 1, 32,
                  decInfo->fptr_stego_image) != 32)
        {
            fclose(decInfo->fptr_output);
            return e_failure;
        }

        ch = 0;

        for (int j = 0; j < 32; j++)
        {
            ch = (ch << 1) | (image_buffer[j] & 1);
        }

        fwrite(&ch, 1, 1, decInfo->fptr_output);
    }

    fclose(decInfo->fptr_output);

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    printf("1. Opening decode file\n");

    if (open_decode_files(decInfo) != e_success)
    {
        return e_failure;
    }

    printf("2. File opened\n");

    printf("3. Decoding magic size\n");

    if (decode_size_of_MS(decInfo) != e_success)
    {
        printf("4. Magic size decode failed\n");
        fclose(decInfo->fptr_stego_image);
        return e_failure;
    }

    printf("4. Magic size = %d\n", decInfo->magic_size);

    printf("5. Decoding magic string\n");

    if (decode_magic_string(decInfo) != e_success)
    {
        printf("6. Magic string decode failed\n");
        fclose(decInfo->fptr_stego_image);
        return e_failure;
    }

    printf("6. Magic string decoded\n");

    printf("7. Decoding extension size\n");

    if (decode_secret_file_extn_size(decInfo) != e_success)
    {
        printf("8. Extension size failed\n");
        return e_failure;
    }

    printf("8. Extension size = %d\n", decInfo->extn_size);

    printf("9. Decoding extension\n");

    if (decode_secret_file_extn(decInfo) != e_success)
    {
        printf("10. Extension failed\n");
        return e_failure;
    }

    printf("10. Extension = %s\n", decInfo->extn_secret_file);

    printf("11. Decoding secret file size\n");

    if (decode_secret_file_size(decInfo) != e_success)
    {
        printf("12. Secret file size failed\n");
        return e_failure;
    }

    printf("12. Secret file size = %ld\n", decInfo->size_secret_file);

    printf("13. Decoding secret data\n");

    if (decode_secret_file_data(decInfo) != e_success)
    {
        printf("14. Secret data failed\n");
        return e_failure;
    }

    printf("14. Secret data decoded\n");

    fclose(decInfo->fptr_stego_image);

    return e_success;
}
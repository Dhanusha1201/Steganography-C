#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"

#define MAGIC_STRING "#*"



Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    /* Check source image */
    if (strstr(argv[2], ".bmp") != NULL)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    /* Check secret file */
    if (strstr(argv[3], ".txt") != NULL)
    {
        encInfo->secret_fname = argv[3];

        /* Store extension */
        strcpy(encInfo->extn_secret_file,".txt");
    }
    else
    {
        return e_failure;
    }

    /* Check output file */
    if (argv[4] == NULL)
    {
        encInfo->stego_image_fname = "stego.bmp";
    }
    else
    {
        if (strstr(argv[4], ".bmp") != NULL)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            return e_failure;
        }
    }

    return e_success;
}

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity

    rewind(fptr_image);
    return width * height * 3;
}


Status open_files(EncodeInfo *encInfo)
{
    // Src Image file

    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling


    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file

    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling

    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file

    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling

    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    /* Move secret file pointer to the end */

    int size=strlen(MAGIC_STRING);

    fseek(encInfo->fptr_secret, 0, SEEK_END);

    /* Calculate size of secret file */

    int size_of_info = strlen(MAGIC_STRING)
                     + sizeof(int)
                     + strlen(encInfo->extn_secret_file)
                     + sizeof(int)
                     + ftell(encInfo->fptr_secret);

    /* Move secret file pointer back to beginning */
    rewind(encInfo->fptr_secret);

    /* Get image capacity */
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    /* Check whether image can hold the secret data */


    if (size_of_info * 8 <= encInfo->image_capacity)
    {
        return e_success;
    }

    return e_failure;
}
void encode_int_image(char *arr, int size)
{
    for(int i = 0; i < 32; i++)
    {
        arr[i] = arr[i] & (~1);

        int get_bit = (size >> (31 - i)) & 1;

        arr[i] = arr[i] | get_bit;
    }
}

Status encode_size_of_MS(EncodeInfo *encInfo)
{
    int size = strlen(MAGIC_STRING);
    char arr[32];

    fread(arr, sizeof(char), 32, encInfo->fptr_src_image);

    encode_int_image(arr, size);

    fwrite(arr, sizeof(char), 32, encInfo->fptr_stego_image);

    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    return encode_magic_string_data(magic_string, encInfo);
}
Status encode_magic_string_data(const char *magic_string, EncodeInfo *encInfo)
{
    int size = strlen(magic_string);
    char arr[32];

    for (int i = 0; i < size; i++)
    {
        fread(arr, sizeof(char), 32, encInfo->fptr_src_image);

        encode_int_image(arr, magic_string[i]);

        fwrite(arr, sizeof(char), 32, encInfo->fptr_stego_image);
    }

    return e_success;
}

Status encode_secret_file_extn_size(EncodeInfo *encInfo)
{
    int size = strlen(encInfo->extn_secret_file);
    char arr[32];

    fread(arr, 1, 32, encInfo->fptr_src_image);

    encode_int_image(arr, size);

    fwrite(arr, 1, 32, encInfo->fptr_stego_image);

    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    int size = strlen(file_extn);
    char arr[32];

    for (int i = 0; i < size; i++)
    {
        fread(arr, sizeof(char), 32, encInfo->fptr_src_image);

        encode_int_image(arr, file_extn[i]);

        fwrite(arr, sizeof(char), 32, encInfo->fptr_stego_image);
    }

    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char arr[32];

    fread(arr, sizeof(char), 32, encInfo->fptr_src_image);

    encode_int_image(arr, file_size);

    fwrite(arr, sizeof(char), 32, encInfo->fptr_stego_image);

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;
    char arr[32];

    rewind(encInfo->fptr_secret);

    while (fread(&ch, sizeof(char), 1, encInfo->fptr_secret) == 1)
    {
        fread(arr, sizeof(char), 32, encInfo->fptr_src_image);

        encode_int_image(arr, ch);

        fwrite(arr, sizeof(char), 32, encInfo->fptr_stego_image);
    }

    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while (fread(&ch, sizeof(char), 1, fptr_src) == 1)
    {
        fwrite(&ch, sizeof(char), 1, fptr_dest);
    }

    return e_success;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char buffer[54];

    rewind(fptr_src_image);

    fread(buffer, 54, 1, fptr_src_image);
    fwrite(buffer, 54, 1, fptr_dest_image);

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    printf("1. do_encoding started\n");

    if (open_files(encInfo) == e_failure)
    {
        printf("2. open_files failed\n");
        return e_failure;
    }

    printf("2. Files opened successfully\n");

    if (check_capacity(encInfo) == e_failure)
    {
        printf("3. check_capacity failed\n");
        return e_failure;
    }

    printf("3. Capacity checked successfully\n");

    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) == e_failure)
    {
        printf("4. BMP header copy failed\n");
        return e_failure;
    }

    printf("4. BMP header copied\n");

    printf("5. Encoding size of magic string...\n");

    if (encode_size_of_MS(encInfo) == e_failure)
    {
        printf("6. encode_size_of_MS failed\n");
        return e_failure;
    }

    printf("6. Size encoded successfully\n");

    printf("7. Encoding magic string: %s\n", MAGIC_STRING);

    if (encode_magic_string(MAGIC_STRING, encInfo) == e_failure)
    {
        printf("8. encode_magic_string failed\n");
        return e_failure;
    }

    printf("8. Magic string encoded successfully\n");

    printf("9. Encoding secret file extension...\n");

    if (encode_secret_file_extn_size(encInfo) == e_failure)
    {
        return e_failure;
    }
    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_failure)
    {
        printf("10. encode_secret_file_extn failed\n");
        return e_failure;
    }

    printf("10. Secret file extension encoded successfully\n");

    printf("11. Encoding secret file size...\n");

    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_failure)
    {
        printf("12. encode_secret_file_size failed\n");
        return e_failure;
    }

    printf("12. Secret file size encoded successfully\n");

    printf("13. Encoding secret file data...\n");

    if (encode_secret_file_data(encInfo) == e_failure)
    {
        printf("14. encode_secret_file_data failed\n");
        return e_failure;
    }

    printf("14. Secret file data encoded successfully\n");

    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) == e_failure)
    {
        printf("15. copy_remaining_img_data failed\n");
        return e_failure;
    }

    printf("15. Remaining image data copied successfully\n");

    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    printf("16. Encoding completed successfully\n");

    return e_success;
}
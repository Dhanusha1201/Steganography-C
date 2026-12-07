#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

typedef struct _DecodeInfo
{
    /* Stego Image info */
    char *stego_image_fname;
    FILE *fptr_stego_image;

    /* Output file info */
    char output_fname[100];
    FILE *fptr_output;

    /* Secret file info */
    int magic_size;
    char extn_secret_file[10];
    int extn_size;
    long size_secret_file;

} DecodeInfo;


/* Decode function prototypes */

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

Status open_decode_files(DecodeInfo *decInfo);

Status decode_magic_string(DecodeInfo *decInfo);

Status decode_secret_file_extn_size(DecodeInfo *decInfo);

Status decode_secret_file_extn(DecodeInfo *decInfo);

Status decode_secret_file_size(DecodeInfo *decInfo);

Status decode_secret_file_data(DecodeInfo *decInfo);

Status do_decoding(DecodeInfo *decInfo);

Status decode_data_from_image(char *data, int size, FILE *fptr_stego_image);

char decode_byte_from_lsb(char *image_buffer);



#endif
/*Name : Dhanusha V*/
/*Date : 3.8.2026*/
/*Descpretion : Developed a C-based data security system to hide confidential text inside BMP images using LSB (Least Significant Bit) encoding.*/
               /*Implemented encoding and decoding, file handling, bitwise operations, and command-line arguments for secure data embedding and extraction.*/


#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
    {
        return e_encode;
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    else if(strcmp(argv[1], "-h") == 0)
    {
        return e_help;
    }
    else
    {
        
        return e_unsupported;
    }
}

int main(int argc, char *argv[])
{
    

    if (argc < 2)
    {
        printf("Error: Missing arguments\n");
        return 0;
    }

   
    OperationType res = check_operation_type(argv);

    if (res == e_encode)
    {
        EncodeInfo encInfo;

        if (read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            do_encoding(&encInfo);
        }
        else
        {
            printf("Error: Invalid encode arguments\n");
            return 0;
        }
    }
    
    else if (res == e_decode)
    {
      DecodeInfo decInfo;

    if (read_and_validate_decode_args(argv, &decInfo) == e_success)
    {
        do_decoding(&decInfo);
    }
    else
    {
        printf("Error: Invalid decode arguments\n");
        return 0;
    }
}
    else
    {
        printf("Error: Unsupported operation\n");
        return 0;
    }

    


/*===============================Help==========================================*/
else if(type==e_help)
{
    
    printf(" gcc *.c\n");
    printf("Encodde : ./a.out -e beautiful.bmp secret.txt stego.bmp\n");
    printf("Decode : ./a.out -d stego.bmp decode.txt\n");
}
/*===============================Unsupport=====================================*/
else
{
    printf("Steps");
    pintf("./a.out -e beautiful.bmp secret.txt stego.bmp\n");
    printf("./a.out -d stego.bmp decode.txt\n");
    return e_failure;
}
  
  return e_success;

}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Define the exact paths and number of images */
#define INPUT_DIR   "C:\\Users\\hp\\Desktop\\Q1.c\\input_images"
#define OUTPUT_DIR  "C:\\Users\\hp\\Desktop\\Q1.c\\Output_images"
#define NUM_IMAGES  31  /* a0.pgm to a30.pgm */

/* Forward declarations */
static int read_image(const char *filename, int *width, int *height, unsigned char **image);
static int write_image(const char *filename, int width, int height, const unsigned char *image);
static void smooth_image(const unsigned char *input, unsigned char *output, int width, int height);

static int read_pgm_token(FILE *file, char *token, size_t token_size)
{
    int ch;
    size_t length = 0;

    while ((ch = fgetc(file)) != EOF) {
        if (isspace((unsigned char)ch)) continue;

        if (ch == '#') {
            while ((ch = fgetc(file)) != EOF && ch != '\n') { }
            continue;
        }
        break;
    }

    if (ch == EOF) return 0;

    do {
        if (length + 1 < token_size)
            token[length++] = (char)ch;

        ch = fgetc(file);

    } while (ch != EOF && !isspace((unsigned char)ch) && ch != '#');

    if (ch == '\r') {
        int next = fgetc(file);
        if (next != '\n' && next != EOF)
            ungetc(next, file);
    }
    else if (ch == '#') {
        while ((ch = fgetc(file)) != EOF && ch != '\n') { }
    }

    token[length] = '\0';
    return 1;
}

static int read_image(const char *filename, int *width, int *height, unsigned char **image)
{
    FILE *file = fopen(filename, "rb");
    char token[64];
    int max_value;
    int pixel_count;

    if (file == NULL) return 0;

    if (!read_pgm_token(file, token, sizeof(token)) ||
        (strcmp(token, "P2") != 0 && strcmp(token, "P5") != 0)) {
        fclose(file);
        return 0;
    }

    int is_ascii_pgm = (strcmp(token, "P2") == 0);

    if (!read_pgm_token(file, token, sizeof(token))) {
        fclose(file);
        return 0;
    }
    *width = atoi(token);

    if (!read_pgm_token(file, token, sizeof(token))) {
        fclose(file);
        return 0;
    }
    *height = atoi(token);

    if (!read_pgm_token(file, token, sizeof(token))) {
        fclose(file);
        return 0;
    }
    max_value = atoi(token);

    if (*width <= 0 || *height <= 0 || max_value <= 0 || max_value > 255) {
        fclose(file);
        return 0;
    }

    pixel_count = (*width) * (*height);

    /* Dynamic memory allocation */
    *image = (unsigned char *)malloc((size_t)pixel_count);

    if (*image == NULL) {
        fclose(file);
        return 0;
    }

    if (is_ascii_pgm) {
        for (int i = 0; i < pixel_count; i++) {
            if (!read_pgm_token(file, token, sizeof(token))) {
                free(*image);
                fclose(file);
                return 0;
            }

            (*image)[i] = (unsigned char)atoi(token);
        }
    }
    else {
        if (fread(*image, sizeof(unsigned char), (size_t)pixel_count, file)
            != (size_t)pixel_count) {
            free(*image);
            fclose(file);
            return 0;
        }
    }

    fclose(file);
    return 1;
}

static int write_image(const char *filename, int width, int height, const unsigned char *image)
{
    FILE *file = fopen(filename, "wb");

    if (file == NULL) return 0;

    fprintf(file, "P5\n%d %d\n255\n", width, height);

    fwrite(image, sizeof(unsigned char), (size_t)width * height, file);

    fclose(file);
    return 1;
}

/* Q1A: Process every pixel using zero padding */
static void smooth_image(const unsigned char *input, unsigned char *output, int width, int height)
{
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {

            int sum = 0;

            for (int row_offset = -1; row_offset <= 1; row_offset++) {
                for (int col_offset = -1; col_offset <= 1; col_offset++) {

                    int r = row + row_offset;
                    int c = col + col_offset;

                    /* Zero padding check */
                    if (r >= 0 && r < height && c >= 0 && c < width) {
                        sum += input[r * width + c];
                    }
                    else {
                        sum += 0;
                    }
                }
            }

            output[row * width + col] = (unsigned char)(sum / 9);
        }
    }
}

int main(void)
{
    /* Create output folder */
    char cmd[512];

    snprintf(cmd, sizeof(cmd), "mkdir \"%s\" 2>nul", OUTPUT_DIR);
    system(cmd);

    char in_filename[512];
    char out_filename[512];

    int processed = 0;

    /* Q1B: Loop through all images */
    for (int i = 0; i < NUM_IMAGES; i++) {

        snprintf(in_filename, sizeof(in_filename), "%s/a%d.pgm", INPUT_DIR, i);
        snprintf(out_filename, sizeof(out_filename), "%s/a%d_out.pgm", OUTPUT_DIR, i);

        int width = 0, height = 0;

        unsigned char *input_image = NULL;
        unsigned char *output_image = NULL;

        if (!read_image(in_filename, &width, &height, &input_image)) {
            continue;
        }

        output_image = (unsigned char *)malloc((size_t)width * height);

        if (output_image == NULL) {
            free(input_image);
            continue;
        }

        smooth_image(input_image, output_image, width, height);

        if (write_image(out_filename, width, height, output_image)) {
            printf("Processed a%d.pgm (%dx%d)\n", i, width, height);
            processed++;
        }

        /* Free memory to prevent memory leaks */
        free(input_image);
        free(output_image);
    }

    printf("\nTotal processed: %d\n", processed);

    return 0;
}

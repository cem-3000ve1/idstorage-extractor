#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>

#define IDSTORAGE_INDEX_COUNT   256
#define IDSTORAGE_BLOCK_SIZE    512
#define IDSTORAGE_INDEX_SIZE    (IDSTORAGE_BLOCK_SIZE)

#define LEAF_EMPTY   0xFFFF
#define LEAF_SPECIAL 0xFFF5

#define LOG(fmt, ...) printf("[IDSTORAGE]: " fmt "\n", ##__VA_ARGS__)

static uint16_t u16(const uint8_t *data, int offset) {
    return (uint16_t)(data[offset] | (data[offset + 1] << 8));
}

static uint8_t *read_partition(const char *path, long *out_size) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        LOG("Failed to open partition: %s", path);
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    uint8_t *data = (uint8_t *)malloc(size);
    if (!data) {
        LOG("malloc failed");
        fclose(f);
        return NULL;
    }

    if (fread(data, 1, size, f) != (size_t)size) {
        LOG("Failed to read partition");
        free(data);
        fclose(f);
        return NULL;
    }

    fclose(f);
    *out_size = size;
    return data;
}

static void extract_leaf(const uint8_t *data, int index, uint16_t leaf, const char *outdir) {
    char path[512];
    snprintf(path, sizeof(path), "%s/leaf_%04X.bin", outdir, leaf);

    FILE *f = fopen(path, "wb");
    if (!f) {
        LOG("Failed to write leaf 0x%04X", leaf);
        return;
    }

    fwrite(data + IDSTORAGE_BLOCK_SIZE * index, 1, IDSTORAGE_BLOCK_SIZE, f);
    fclose(f);

    LOG("Extracted leaf 0x%04X", leaf);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: extract_idstorage <idstorage-partition.bin> <output-directory/>\n");
        return 1;
    }

    const char *partition_path = argv[1];
    const char *output_dir     = argv[2];

    LOG("Opening partition %s", partition_path);

    long size = 0;
    uint8_t *data = read_partition(partition_path, &size);
    if (!data)
        return 1;

    LOG("Starting extraction to %s", output_dir);

    int extracted = 0;
    for (int index = 0; index < IDSTORAGE_INDEX_COUNT; index++) {
        uint16_t leaf = u16(data, index * 2);

        if (leaf == LEAF_EMPTY || leaf == LEAF_SPECIAL)
            continue;

        extract_leaf(data, index, leaf, output_dir);
        extracted++;
    }

    LOG("Done. %d leaf(s) extracted", extracted);

    free(data);
    return 0;
}
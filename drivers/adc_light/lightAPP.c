#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define ADC_CHANNEL 3

struct light_adc {
    int raw;
    float scale;
    float voltage;
};

static int file_read_string(const char *filename, char *buf, size_t len)
{
    FILE *fp;

    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("can't open %s: %s\n", filename, strerror(errno));
        return -1;
    }

    if (fscanf(fp, "%63s", buf) != 1) {
        printf("read %s failed\n", filename);
        fclose(fp);
        return -1;
    }

    fclose(fp);
    return 0;
}

static int find_adc_file(const char *name, char *path, size_t len)
{
    DIR *dir;
    struct dirent *entry;
    char candidate[256];

    dir = opendir("/sys/bus/iio/devices");
    if (dir == NULL) {
        printf("can't open iio devices: %s\n", strerror(errno));
        return -1;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strncmp(entry->d_name, "iio:device", 10))
            continue;

        snprintf(candidate, sizeof(candidate),
                 "/sys/bus/iio/devices/%s/%s", entry->d_name, name);
        if (access(candidate, R_OK) == 0) {
            snprintf(path, len, "%s", candidate);
            closedir(dir);
            return 0;
        }
    }

    closedir(dir);
    return -1;
}

static int light_adc_read(struct light_adc *dev)
{
    char raw_path[256];
    char scale_path[256];
    char raw_name[32];
    char str[64];
    char *last_slash;

    snprintf(raw_name, sizeof(raw_name), "in_voltage%d_raw", ADC_CHANNEL);

    if (find_adc_file(raw_name, raw_path, sizeof(raw_path)) < 0) {
        printf("can't find %s\n", raw_name);
        return -1;
    }

    snprintf(scale_path, sizeof(scale_path), "%s", raw_path);
    last_slash = strrchr(scale_path, '/');
    if (last_slash == NULL)
        return -1;
    snprintf(last_slash + 1, sizeof(scale_path) - (last_slash + 1 - scale_path),
             "in_voltage_scale");

    if (file_read_string(raw_path, str, sizeof(str)) < 0)
        return -1;
    dev->raw = atoi(str);

    if (file_read_string(scale_path, str, sizeof(str)) < 0)
        return -1;
    dev->scale = atof(str);

    dev->voltage = dev->raw * dev->scale / 1000.0f;
    return 0;
}

int main(int argc, char *argv[])
{
    struct light_adc light;

    (void)argc;
    (void)argv;

    while (1) {
        if (light_adc_read(&light) == 0)
            printf("light raw: %d, voltage: %.3fV\n", light.raw, light.voltage);

        usleep(200000);
    }

    return 0;
}

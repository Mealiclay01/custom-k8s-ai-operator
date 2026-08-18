#include "local_llm_operator.h"

#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static size_t write_file_cb(void *contents, size_t size, size_t nmemb, void *userp) {
    FILE *fp = (FILE *)userp;
    size_t written = fwrite(contents, size, nmemb, fp);
    return written;
}

static bool sha256_matches(const char *path, const char *expected_sha256) {
    FILE *fp;
    char cmd[512];
    char output[256] = {0};
    if (expected_sha256 == NULL || expected_sha256[0] == '\0') {
        return true;
    }

    snprintf(cmd, sizeof(cmd), "sha256sum \"%s\" 2>/dev/null | awk '{print $1}'", path);
    fp = popen(cmd, "r");
    if (fp == NULL) {
        return false;
    }
    if (fgets(output, sizeof(output), fp) == NULL) {
        pclose(fp);
        return false;
    }
    pclose(fp);

    output[strcspn(output, "\r\n")] = '\0';
    return strcmp(output, expected_sha256) == 0;
}

bool model_downloader_download_and_verify(const LocalLLMResource *resource, const char *target_dir, const char *expected_sha256, char *error_buf, size_t error_len) {
    CURL *curl;
    FILE *fp;
    char url[512];
    char out_path[LOCAL_LLM_MAX_PATH_LEN];

    if (resource == NULL || target_dir == NULL || target_dir[0] == '\0') {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "invalid model download request");
        }
        return false;
    }

    snprintf(url, sizeof(url), "%s", resource->spec.source_url[0] != '\0' ? resource->spec.source_url : "https://example.invalid/model.bin");
    snprintf(out_path, sizeof(out_path), "%s/model.bin", target_dir);

    mkdir(target_dir, 0777);
    fp = fopen(out_path, "wb");
    if (fp == NULL) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "unable to open %s for download", out_path);
        }
        return false;
    }

    curl = curl_easy_init();
    if (!curl) {
        fclose(fp);
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "curl init failed");
        }
        return false;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_file_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 120L);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    fclose(fp);

    if (res != CURLE_OK) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "download failed: %s", curl_easy_strerror(res));
        }
        return false;
    }

    if (!sha256_matches(out_path, expected_sha256)) {
        if (error_buf != NULL && error_len > 0) {
            snprintf(error_buf, error_len, "checksum mismatch for %s", out_path);
        }
        return false;
    }

    return true;
}

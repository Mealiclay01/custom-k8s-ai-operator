#include <stdio.h>

int test_config(void);
int test_crd_parser(void);
int test_scheduler(void);
int test_model_cache(void);
int test_status(void);
int test_downloader(void);
int test_controller_loop(void);

int main(void) {
    int rc = 0;

    rc |= test_config();
    if (rc != 0) {
        fprintf(stderr, "test_config failed\n");
        return rc;
    }

    rc |= test_crd_parser();
    if (rc != 0) {
        fprintf(stderr, "test_crd_parser failed\n");
        return rc;
    }

    rc |= test_scheduler();
    if (rc != 0) {
        fprintf(stderr, "test_scheduler failed\n");
        return rc;
    }

    rc |= test_model_cache();
    if (rc != 0) {
        fprintf(stderr, "test_model_cache failed\n");
        return rc;
    }

    rc |= test_status();
    if (rc != 0) {
        fprintf(stderr, "test_status failed\n");
        return rc;
    }

    rc |= test_downloader();
    if (rc != 0) {
        fprintf(stderr, "test_downloader failed\n");
        return rc;
    }

    rc |= test_controller_loop();
    if (rc != 0) {
        fprintf(stderr, "test_controller_loop failed\n");
        return rc;
    }

    puts("All operator tests passed");
    return 0;
}

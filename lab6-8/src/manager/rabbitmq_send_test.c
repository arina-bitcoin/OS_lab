
#include <stdio.h>
#include <stdlib.h>

#include "rabbitmq_client.h"

int main(void) {
    int worker_id;
    char message[256];

    printf("Enter Worker ID: ");
    fflush(stdout);

    if (scanf("%d", &worker_id) != 1) {
        fprintf(stderr, "Invalid Worker ID\n");
        return 1;
    }

    printf("Enter message: ");
    fflush(stdout);

    if (scanf(" %255[^\n]", message) != 1) {
        fprintf(stderr, "Invalid message\n");
        return 1;
    }

    if (rabbitmq_send_to_worker(worker_id, message) != 0) {
        fprintf(stderr, "Failed to send message\n");
        return 1;
    }

    return 0;
}

#ifndef CONFIG_H
#define CONFIG_H

#define RABBITMQ_HOST "localhost"
#define RABBITMQ_PORT 5672
#define RABBITMQ_USER "guest"
#define RABBITMQ_PASSWORD "guest"
#define RABBITMQ_VHOST "/"

#define MANAGER_REPLY_QUEUE "manager.replies"
#define WORKER_QUEUE_PREFIX "worker."

#define MESSAGE_MAX_SIZE 256

#define MAX_NODES 100

#endif

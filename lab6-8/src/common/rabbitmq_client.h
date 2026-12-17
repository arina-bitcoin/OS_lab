#ifndef RABBITMQ_CLIENT_H
#define RABBITMQ_CLIENT_H

int rabbitmq_send_to_worker(int id, const char *message);

#endif

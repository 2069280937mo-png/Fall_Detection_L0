#ifndef AWS_JOBS_H_
#define AWS_JOBS_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool aws_jobs_build_notify_next_topic(char *out, size_t out_size);
void aws_jobs_handle_message(const char *topic, uint16_t topic_len, const char *payload, size_t payload_len);

#endif

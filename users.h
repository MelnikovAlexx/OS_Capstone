#ifndef USERS_H
#define USERS_H

#include "client.h"

int valid_username(const char *username);
int username_taken(Client clients[], const char *username);

Client *find_user(Client clients[], const char *username);
void disconnect_client(Client *client);

#endif

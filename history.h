#ifndef HISTORY_H
#define HISTORY_H

int save_message(const char *sender, const char *recipient, const char *message);

void show_history(int client_fd, const char *username, const char *peer, const char *query);

#endif

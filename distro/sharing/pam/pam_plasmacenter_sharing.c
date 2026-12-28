/* Tells the sharing service the password that somebody has just typed to sign in, unlock the screen or
 * change it, so that the shared folders of this computer have the same one.
 *
 *   auth     optional pam_plasmacenter_sharing.so
 *   password optional pam_plasmacenter_sharing.so
 *
 * It only speaks if the service waits for that account, which is when it has access to some folder.
 * Whether the password is right is checked by the service: here nothing is asked, stored or decided, and
 * signing in never waits nor fails because of this. */
#include <errno.h>
#include <security/pam_ext.h>
#include <security/pam_modules.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <syslog.h>
#include <unistd.h>

#ifndef RUN_DIR
#define RUN_DIR "/run/plasmacenter-sharing"
#endif

static void tell(pam_handle_t *pamh)
{
    const char *user = NULL;
    const void *item = NULL;
    if (pam_get_item(pamh, PAM_USER, (const void **)&user) != PAM_SUCCESS || !user || !*user || strchr(user, '/') || user[0] == '.') {
        return;
    }
    if (pam_get_item(pamh, PAM_AUTHTOK, &item) != PAM_SUCCESS || !item) {
        return;
    }
    const char *password = item;
    char message[1024];
    const size_t userSize = strlen(user) + 1;
    const size_t passwordSize = strlen(password) + 1;
    if (passwordSize == 1 || userSize + passwordSize > sizeof(message)) {
        return;
    }

    char marker[512];
    if (snprintf(marker, sizeof(marker), "%s/waiting/%s", RUN_DIR, user) >= (int)sizeof(marker) || access(marker, F_OK) != 0) {
        return;
    }
    const int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0) {
        return;
    }
    struct sockaddr_un address = {.sun_family = AF_UNIX, .sun_path = RUN_DIR "/password"};
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) == 0) {
        memcpy(message, user, userSize);
        memcpy(message + userSize, password, passwordSize);
        /* It fits in the buffer of the socket: it does not wait for anybody to read it. */
        if (send(fd, message, userSize + passwordSize, MSG_NOSIGNAL) < 0) {
            pam_syslog(pamh, LOG_WARNING, "the sharing service does not answer: %s", strerror(errno));
        }
        explicit_bzero(message, sizeof(message));
    }
    close(fd);
}

int pam_sm_authenticate(pam_handle_t *pamh, int flags, int argc, const char **argv)
{
    (void)flags, (void)argc, (void)argv;
    tell(pamh);
    return PAM_IGNORE;
}

int pam_sm_setcred(pam_handle_t *pamh, int flags, int argc, const char **argv)
{
    (void)pamh, (void)flags, (void)argc, (void)argv;
    return PAM_IGNORE;
}

int pam_sm_chauthtok(pam_handle_t *pamh, int flags, int argc, const char **argv)
{
    (void)argc, (void)argv;
    /* The first round only checks the old one. */
    if (flags & PAM_UPDATE_AUTHTOK) {
        tell(pamh);
    }
    return PAM_IGNORE;
}

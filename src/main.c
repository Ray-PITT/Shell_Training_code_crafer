#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <ctype.h>
#include <stddef.h>

#define True 1
#define False 0

int main(int argc, char *argv[]) {
  // Flush after every printf
  setbuf(stdout, NULL);

  while (True) {
    printf("$ ");

    char command[1024];

    // (Option sécurité) si EOF / erreur, on sort proprement
    if (fgets(command, sizeof(command), stdin) == NULL) {
      break;
    }

    command[strcspn(command, "\n")] = '\0'; // Remove trailing newline

    if (strncmp(command, "type", 4) == 0 && (command[4] == '\0' || command[4] == ' ')) {

      const char *tableau_commandes[] = {"echo", "exit", "type","pwd"};
      int count = sizeof(tableau_commandes) / sizeof(tableau_commandes[0]);

      int j = 4;
      while (command[j] == ' ') {
        j++;
      }

      int found = 0;

      for (int i = 0; i < count; i++) {
        if (strcmp(command + j, tableau_commandes[i]) == 0) {
          printf("%s is a shell builtin\n", tableau_commandes[i]);
          found = 1;
          break;
        }
      }

      if (found == 0) {
        char save_path[8000];
        char *path = getenv("PATH");

        if (path != NULL) {
          // Copie au maximum 7999 caractères pour garder une place pour '\0'
          strncpy(save_path, path, sizeof(save_path) - 1);
          // On force la fin de chaîne au cas où PATH est trop long
          save_path[sizeof(save_path) - 1] = '\0';

          char *token = strtok(save_path, ":");

          while (token != NULL) {
            char full[1024];
            char *cmd = command + j;   // commande recherchée pour "type"
            char sep = '/';
            char *dir = token;

            snprintf(full, sizeof(full), "%s%c%s", dir, sep, cmd);

            if (access(full, X_OK) == 0) {
              printf("%s is %s\n", cmd, full);
              found = 1;
              break;
            }

            token = strtok(NULL, ":");
          }

          if (found == 0) {
            printf("%s: not found\n", command + j);
          }
        } else {
          save_path[0] = '\0';
        }
      }

    } else if (strncmp(command, "echo", 4) == 0 && (command[4] == '\0' || command[4] == ' ')) {

      if (command[4] == '\0') { // si l'utilisateur tape juste "echo"
        printf("\n");
      } else {
        printf("%s\n", command + 5);
      }

    } else if (strcmp(command, "exit") == 0) {

      break;

    } else if (strcmp(command, "pwd") == 0) {
      char cwd[1024];
      if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf("%s\n", cwd);
      } else {
        perror("getcwd");
      }

    } else {
      char *argv_cmd[64]; // liste de pointeurs vers des mots (arguments)
      int argc_cmd = 0;   // nombre d'arguments de la commande
      char *prog = NULL;  // nom du programme (argv_cmd[0])
      char *token = strtok(command, " ");
      char full[1024];
      int found = 0;

      while (token != NULL && argc_cmd < 63) {
        argv_cmd[argc_cmd++] = token;
        token = strtok(NULL, " ");
      }

      argv_cmd[argc_cmd] = NULL; // Terminer la liste d'arguments par NULL

      // Ligne vide -> on réaffiche le prompt
      if (argc_cmd == 0) {
        continue;
      }

      prog = argv_cmd[0]; // le nom du programme est le premier mot

      char save_path[8000];
      char *path = getenv("PATH");

      if (path != NULL) {
        // Copie au maximum 7999 caractères pour garder une place pour '\0'
        strncpy(save_path, path, sizeof(save_path) - 1);
        // On force la fin de chaîne au cas où PATH est trop long
        save_path[sizeof(save_path) - 1] = '\0';

        token = strtok(save_path, ":");
        while (token != NULL) {
          char sep = '/';
          char *dir = token;

          snprintf(full, sizeof(full), "%s%c%s", dir, sep, prog);

          if (access(full, X_OK) == 0) {
            found = 1;
            break;
          }

          token = strtok(NULL, ":");
        }
      }

      if (found == 1) {
        if (fork() == 0) { // processus enfant
          execv(full, argv_cmd); // exécute le programme avec les arguments
          perror("execv");       // en cas d'erreur
          exit(EXIT_FAILURE);    // termine le processus enfant en cas d'erreur
        } else { // processus parent
          wait(NULL); // attend que le processus enfant termine
        }
      } else {
        printf("%s: not found\n", prog);
      }
    }
  }

  return 0;
}


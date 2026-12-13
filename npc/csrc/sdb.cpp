#include "../include/common.h"
#include "../include/debug.h"
#include "../include/isa.h"
#include "../include/paddr.h"
#include <cstdio>
#include <readline/history.h>
#include <readline/readline.h>
#include <sys/types.h>
/* #include "memory/host.h" */ // include how to write and read memory
/* #include "memory/vaddr.h" */

/* We use the `readline' library to provide more flexibility to read from stdin.
 */

static int cmd_si(char *args);
static int cmd_info(char *args);

extern void cpu_exec(u_int64_t n);

static char *rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(npc) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}

static int cmd_q(char *args) {
  // Preserve the execution result so quitting cannot hide a failure.
  if (npc_state.state != NPC_ABORT && npc_state.state != NPC_END) {
    npc_state.state = NPC_QUIT;
  }
  return -1;
}

static int cmd_help(char *args);

static struct {
  const char *name;
  const char *description;
  int (*handler)(char *);
} cmd_table[] = {
    {"help", "Display information about all supported commands", cmd_help},
    {"c", "Continue the execution of the program", cmd_c},
    {"q", "Exit NPC", cmd_q},

    /* TODO: Add more commands */
    {"si", "let the program execute n steps then suspend,e.g si 10", cmd_si},
    {"info", "printf all the value of regs.e.g info r or info w", cmd_info},

    /* { "x", "scan memory,e.g. x 10 0x80000000", cmd_x}, */
    /* {"p", "Usage: p EXPR. Calculate the expression, e.g. p $eax + 1", cmd_p
       }, */
    /* {"w", "Usage: w EXPR.Watch the variation of value of the expr,e.g w a
       ",cmd_w}, */
    /* {"d", "Usage: d EXPR.delete the expr that you want. e.g d num ",cmd_d},
     */
};

#define NR_CMD ARRLEN(cmd_table)

static int cmd_si(char *args) {
  char *arg0 = strtok(NULL, " ");
  char *arg1 = strtok(NULL, " ");
  int N = 1;
  if (arg1 != NULL) {
    printf("more than one argument\n");
  } else {
    if (arg0 == NULL) {
      N = 1;
      cpu_exec(N);
    } else {
      sscanf(arg0, "%d", &N);
      if (N < 0 || N > 99) {
        printf("please enter number between 1~99\n");
        return 0;
      } else {
        cpu_exec(N);
      }
    }
  }
  return 0;
}

static int cmd_info(char *args) {
  char *arg0 = strtok(NULL, " ");
  char *arg1 = strtok(NULL, " ");
  char s;
  if (arg1 != NULL) {
    printf("more than one argument\n");
  } else if (arg0 == NULL) {
    printf("please choose argument 'r' or 'w'\n");
  } else {
    sscanf(arg0, "%c", &s);
    if (s == 'r') {
      isa_reg_display();
    } else if (s == 'w') {
      printf("watchpoint did not complete yet\n");
      // wp_display();
    } else {
      printf("unknown command %s\n", arg0);
    }
  }
  return 0;
}

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  } else {
    for (i = 0; i < NR_CMD; i++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

static int is_batch_mode = false;

void sdb_set_batch_mode() { is_batch_mode = true; }

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL;) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) {
      continue;
    }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) {
          return;
        }
        break;
      }
    }

    if (i == NR_CMD) {
      printf("Unknown command '%s'\n", cmd);
    }
  }
}

#include "../include/common.h"
#include "../include/utils.h"

FILE *log_fp = nullptr;
void init_log(const char *log_file) {
  log_fp = stdout;
  if (log_file != NULL) {
    FILE *fp = fopen(log_file, "w");
    Assert(fp, "Can not open '%s'", log_file);
    log_fp = fp;
  }
  Log("Log is written to %s", log_file ? log_file : "stdout");
}
void close_log() {
  if (log_fp != nullptr && log_fp != stdout) {
    fclose(log_fp);
    log_fp = nullptr;
  }
}

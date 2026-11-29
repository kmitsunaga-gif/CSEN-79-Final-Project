
/*1. Read the command-line flags: `--quiet`, your swap flag (for example `--impl=main|alt`), and for Project 2, `--inbox K`.
2. Pick which structure implementation to use.
3. Call the code in `commands.h` to read standard input. */


void executeLine( Book& book, const std:: string& line, std:: size_t& command_num, ){

  std:: istringstream iss(line);
  std:: string cmd;
  if (! (iss >> cmd) || cmd[0] == '#'){
    return;
  }
  ++ command_num;
  
}

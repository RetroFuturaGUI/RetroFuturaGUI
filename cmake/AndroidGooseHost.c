/* A Goose binding's Android host. Goose compiles the project's host program to one C file, whose main AndroidHost.cmake
   renames goose_program_main (-Dmain=goose_program_main), so the app's RetroFuturaGUI_AppMain can run it from this
   library the way it runs Rust's and C#'s: through RetroFuturaGUI_HostMain. --rfg-android is how the program knows it
   runs on Android (rfg::is_android), which Goose can't ask the system. */
int goose_program_main(int argc, char** argv);

__attribute__((visibility("default"))) void RetroFuturaGUI_HostMain(void)
{
    char program[] = "RetroFuturaGUI_GooseHost";
    char android[] = "--rfg-android";
    char* argv[] = { program, android, 0 };
    goose_program_main(2, argv);
}
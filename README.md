# Student Management System

A menu-driven student management system written in standard C. It can add,
list, search, update, and delete student records. Records are saved in
`students.dat` in the current working directory.

## Build

With GCC:

```sh
gcc -std=c11 -Wall -Wextra -pedantic main.c -o student_management
```

On Windows, run `student_management.exe`. On macOS or Linux, run
`./student_management`.

The program stores records in a binary file, so keep `students.dat` with the
same build of the application.

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STUDENTS 1000
#define NAME_LENGTH 100
#define DATA_FILE "students.dat"

typedef struct {
    int id;
    char name[NAME_LENGTH];
    int age;
    float grade;
} Student;

static Student students[MAX_STUDENTS];
static size_t student_count;
static int has_unsaved_changes;

static int read_line(const char *prompt, char *buffer, size_t size)
{
    size_t length;

    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
        return 1;
    }

    if (!feof(stdin)) {
        int character;
        while ((character = getchar()) != '\n' && character != EOF) {
        }
        return -1;
    }

    return 1;
}

static int read_integer(const char *prompt, int minimum, int maximum, int *value)
{
    char input[128];

    for (;;) {
        char *end;
        long parsed;
        int result = read_line(prompt, input, sizeof(input));

        if (result == 0) {
            return 0;
        }
        if (result < 0) {
            puts("Input is too long. Please try again.");
            continue;
        }

        errno = 0;
        parsed = strtol(input, &end, 10);
        while (isspace((unsigned char)*end)) {
            end++;
        }
        if (end == input || *end != '\0' || errno == ERANGE ||
            parsed < minimum || parsed > maximum) {
            printf("Enter a whole number from %d to %d.\n", minimum, maximum);
            continue;
        }

        *value = (int)parsed;
        return 1;
    }
}

static int read_grade(const char *prompt, float *grade)
{
    char input[128];

    for (;;) {
        char *end;
        float parsed;
        int result = read_line(prompt, input, sizeof(input));

        if (result == 0) {
            return 0;
        }
        if (result < 0) {
            puts("Input is too long. Please try again.");
            continue;
        }

        errno = 0;
        parsed = strtof(input, &end);
        while (isspace((unsigned char)*end)) {
            end++;
        }
        if (end == input || *end != '\0' || errno == ERANGE ||
            !isfinite(parsed) || parsed < 0.0f || parsed > 100.0f) {
            puts("Enter a valid grade from 0 to 100.");
            continue;
        }

        *grade = parsed;
        return 1;
    }
}

static int read_name(char name[NAME_LENGTH])
{
    for (;;) {
        char input[NAME_LENGTH];
        char *start;
        size_t length;
        int result = read_line("Name: ", input, sizeof(input));

        if (result == 0) {
            return 0;
        }
        if (result < 0) {
            puts("Name is too long. Please try again.");
            continue;
        }

        start = input;
        while (isspace((unsigned char)*start)) {
            start++;
        }
        length = strlen(start);
        while (length > 0 && isspace((unsigned char)start[length - 1])) {
            length--;
        }
        if (length == 0) {
            puts("Name cannot be empty.");
            continue;
        }

        memmove(name, start, length);
        name[length] = '\0';
        return 1;
    }
}

static int find_student(int id)
{
    size_t index;

    for (index = 0; index < student_count; index++) {
        if (students[index].id == id) {
            return (int)index;
        }
    }
    return -1;
}

static int save_students(void)
{
    FILE *file = fopen(DATA_FILE, "wb");
    int saved = 1;

    if (file == NULL) {
        perror("Could not open the student data file for saving");
        return 0;
    }

    if (student_count > 0 &&
        fwrite(students, sizeof(students[0]), student_count, file) != student_count) {
        perror("Could not write student records");
        saved = 0;
    }
    if (fclose(file) != 0) {
        perror("Could not close the student data file");
        saved = 0;
    }

    if (saved) {
        has_unsaved_changes = 0;
    }
    return saved;
}

static int valid_student(const Student *student)
{
    return student->id > 0 &&
           memchr(student->name, '\0', sizeof(student->name)) != NULL &&
           student->name[0] != '\0' &&
           student->age >= 3 && student->age <= 120 &&
           isfinite(student->grade) &&
           student->grade >= 0.0f && student->grade <= 100.0f;
}

static int load_students(void)
{
    FILE *file = fopen(DATA_FILE, "rb");
    size_t count = 0;

    if (file == NULL) {
        if (errno == ENOENT) {
            return 1;
        }
        perror("Could not open the student data file");
        return 0;
    }

    for (;;) {
        Student student;
        size_t bytes_read = fread(&student, 1, sizeof(student), file);

        if (bytes_read == 0) {
            if (ferror(file)) {
                perror("Could not read the student data file");
                fclose(file);
                return 0;
            }
            break;
        }
        if (bytes_read != sizeof(student) || count == MAX_STUDENTS ||
            !valid_student(&student)) {
            fprintf(stderr, "The student data file is invalid or damaged.\n");
            fclose(file);
            return 0;
        }
        students[count++] = student;
    }

    if (fclose(file) != 0) {
        perror("Could not close the student data file");
        return 0;
    }
    student_count = count;

    for (count = 0; count < student_count; count++) {
        size_t other;
        for (other = count + 1; other < student_count; other++) {
            if (students[count].id == students[other].id) {
                fprintf(stderr, "The student data file contains duplicate IDs.\n");
                return 0;
            }
        }
    }

    return 1;
}

static void print_student(const Student *student)
{
    printf("%-8d %-30s %-8d %.2f\n",
           student->id, student->name, student->age, student->grade);
}

static void list_students(void)
{
    size_t index;

    if (student_count == 0) {
        puts("No students have been added yet.");
        return;
    }

    printf("%-8s %-30s %-8s %s\n", "ID", "Name", "Age", "Grade");
    printf("------------------------------------------------------------\n");
    for (index = 0; index < student_count; index++) {
        print_student(&students[index]);
    }
}

static void add_student(void)
{
    Student student;
    int index;

    if (student_count == MAX_STUDENTS) {
        puts("The student list is full.");
        return;
    }
    if (!read_integer("Student ID: ", 1, INT_MAX, &student.id)) {
        return;
    }
    if (find_student(student.id) >= 0) {
        puts("That student ID is already in use.");
        return;
    }
    if (!read_name(student.name) ||
        !read_integer("Age: ", 3, 120, &student.age) ||
        !read_grade("Grade (0-100): ", &student.grade)) {
        return;
    }

    index = (int)student_count;
    students[index] = student;
    student_count++;
    has_unsaved_changes = 1;
    if (save_students()) {
        puts("Student added and saved.");
    } else {
        puts("Student added in memory, but could not be saved.");
    }
}

static void search_student(void)
{
    int id;
    int index;

    if (!read_integer("Student ID to search for: ", 1, INT_MAX, &id)) {
        return;
    }
    index = find_student(id);
    if (index < 0) {
        puts("Student not found.");
        return;
    }

    printf("%-8s %-30s %-8s %s\n", "ID", "Name", "Age", "Grade");
    print_student(&students[index]);
}

static void update_student(void)
{
    Student updated;
    int id;
    int index;

    if (!read_integer("Student ID to update: ", 1, INT_MAX, &id)) {
        return;
    }
    index = find_student(id);
    if (index < 0) {
        puts("Student not found.");
        return;
    }

    updated = students[index];
    puts("Enter the student's updated details.");
    if (!read_name(updated.name) ||
        !read_integer("Age: ", 3, 120, &updated.age) ||
        !read_grade("Grade (0-100): ", &updated.grade)) {
        return;
    }

    students[index] = updated;
    has_unsaved_changes = 1;
    if (save_students()) {
        puts("Student updated and saved.");
    } else {
        puts("Student updated in memory, but could not be saved.");
    }
}

static void delete_student(void)
{
    int id;
    int index;
    size_t remaining;

    if (!read_integer("Student ID to delete: ", 1, INT_MAX, &id)) {
        return;
    }
    index = find_student(id);
    if (index < 0) {
        puts("Student not found.");
        return;
    }

    remaining = student_count - (size_t)index - 1;
    memmove(&students[index], &students[index + 1],
            remaining * sizeof(students[0]));
    student_count--;
    has_unsaved_changes = 1;
    if (save_students()) {
        puts("Student deleted and saved.");
    } else {
        puts("Student deleted in memory, but could not be saved.");
    }
}

int main(void)
{
    int choice;

    if (!load_students()) {
        return EXIT_FAILURE;
    }
    printf("Student Management System (%lu record%s loaded)\n",
           (unsigned long)student_count, student_count == 1 ? "" : "s");

    for (;;) {
        puts("\n1. Add student");
        puts("2. List students");
        puts("3. Search student");
        puts("4. Update student");
        puts("5. Delete student");
        puts("0. Save and exit");

        if (!read_integer("Choose an option: ", 0, 5, &choice)) {
            puts("\nInput closed.");
            break;
        }

        switch (choice) {
        case 1:
            add_student();
            break;
        case 2:
            list_students();
            break;
        case 3:
            search_student();
            break;
        case 4:
            update_student();
            break;
        case 5:
            delete_student();
            break;
        case 0:
            if (has_unsaved_changes && !save_students()) {
                return EXIT_FAILURE;
            }
            puts("Goodbye.");
            return EXIT_SUCCESS;
        }

        if (has_unsaved_changes) {
            puts("Warning: there are changes that have not been saved.");
        }
    }

    if (has_unsaved_changes && !save_students()) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

/*
 * This file is part of the Snippets project.
 * Copyright 2026 Edward V. Emelianov <edward.emelianoff@gmail.com>.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <string.h>
#include <usefull_macros.h>

int main(int argc, char **argv){
    if(argc == 1){
        fprintf(stderr, "Usage: %s \"text1\" ... \"textn\" to sort entered text strings\n\n", __progname);
        return -1;
    }
    qsort(&argv[1], argc - 1, sizeof(char*), sl_cmpstring);
    printf("Sorted strings ([len] string):\n");
    for(int i = 1; i < argc; ++i){
        printf("\t[%03zd] %s\n", strlen(argv[i]), argv[i]);
    }
    printf("\n");
    return 0;
}

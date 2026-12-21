/*
    This file is part of xm2nes.

    xm2btn is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    xm2btn is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with xm2btn.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xm.h"

extern int convert_xm_to_btn(const struct xm *, const char *, FILE *);

static char program_version[] = "xm2btn 1.0";

/* Prints usage message and exits. */
static void usage()
{
    printf(
        "Usage: xm2btn [--output=FILE]\n"
        "              [--verbose]\n"
        "              [--help] [--usage] [--version]\n"
        "              FILE\n");
    exit(0);
}

/* Prints help message and exits. */
static void help()
{
    printf("Usage: xm2btn [OPTION...] FILE\n"
           "xm2btn converts Fasttracker ][ eXtended Module (XM) files to D-pad Hero button data.\n\n"
           "Options:\n\n"
           "  --output=FILE                   Store output in FILE\n"
           "  --verbose                       Print progress information to standard output\n"  
           "  --help                          Give this help list\n"
           "  --usage                         Give a short usage message\n"
           "  --version                       Print program version\n");
    exit(0);
}

/* Prints version and exits. */
static void version()
{
    printf("%s\n", program_version);
    exit(0);
}

/**
  Program entrypoint.
*/
int main(int argc, char *argv[])
{
    int verbose = 0;
    const char *input_filename = 0;
    const char *output_filename = 0;
    /* Process arguments. */
    {
        char *p;
        while ((p = *(++argv))) {
            if (!strncmp("--", p, 2)) {
                const char *opt = &p[2];
                if (!strncmp("output=", opt, 7)) {
                    output_filename = &opt[7];
                } else if (!strcmp("verbose", opt)) {
                    verbose = 1;
                } else if (!strcmp("help", opt)) {
                    help();
                } else if (!strcmp("usage", opt)) {
                    usage();
                } else if (!strcmp("version", opt)) {
                    version();
                } else {
                    fprintf(stderr, "xm2btn: unrecognized option `%s'\n"
			    "Try `xm2btn --help' or `xm2btn --usage' for more information.\n", p);
                    return(-1);
                }
            } else {
                input_filename = p;
            }
        }
    }

    if (!input_filename) {
        fprintf(stderr, "xm2btn: no filename given\n"
                        "Try `xm2btn --help' or `xm2btn --usage' for more information.\n");
        return(-1);
    }

    {
        struct xm xm;
        FILE *in = fopen(input_filename, "rb");
        FILE *out = stdout;
        int result;
        if (!in) {
            fprintf(stderr, "xm2btn: cannot read %s\n", input_filename);
            return 1;
        }
        result = xm_read(in, &xm);
        fclose(in);
        if (result != XM_NO_ERROR) {
            fprintf(stderr, "xm2btn: invalid XM file %s (error %d)\n", input_filename, result);
            return 1;
        }
        if (xm.header.channel_count < 7) {
            fprintf(stderr, "xm2btn: expected at least 7 channels\n");
            xm_destroy(&xm);
            return 1;
        }
        if (output_filename) {
            if (!strcmp(input_filename, output_filename) ||
                !(out = fopen(output_filename, "w"))) {
                fprintf(stderr, "xm2btn: cannot write %s\n", output_filename);
                xm_destroy(&xm);
                return 1;
            }
        }

        if (verbose)
            xm_print_header(&xm.header, stdout);

        if (verbose)
            fprintf(stdout, "Converting...\n");

        {
            char *prefix;
            int len;
            char *last_dot = strrchr(input_filename, '.');
            if (!last_dot)
                len = strlen(input_filename);
            else
                len = last_dot - input_filename;
            prefix = (char *)malloc(len + 2);
            if (!prefix) {
                xm_destroy(&xm);
                if (out != stdout)
                    fclose(out);
                return 1;
            }
            prefix[len] = '_';
            prefix[len+1] = '\0';
            memcpy(prefix, input_filename, len);

            result = convert_xm_to_btn(&xm, prefix, out);

            free(prefix);
        }
        if (ferror(out))
            result = 1;
        if ((out == stdout ? fflush(out) : fclose(out)) != 0)
            result = 1;
        if (result) {
            fprintf(stderr, "xm2btn: button data conversion failed\n");
            xm_destroy(&xm);
            return 1;
        }

        if (verbose)
            fprintf(stdout, "Done.\n");

        xm_destroy(&xm);
    }
    return 0;
}

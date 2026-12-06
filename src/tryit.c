/* Exercise the public librematch API. */
#include <getopt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "librematch.h"

enum { MINIMAL = 256, NOTBOL, NOTEOL };

static const struct option options[] = {
    {"all", no_argument, NULL, 'a'},
    {"basic", no_argument, NULL, 'b'},
    {"extended", no_argument, NULL, 'E'},
    {"ignore-case", no_argument, NULL, 'i'},
    {"newline", no_argument, NULL, 'n'},
    {"quiet", no_argument, NULL, 'q'},
    {"escape", required_argument, NULL, 'e'},
    {"minimal", no_argument, NULL, MINIMAL},
    {"notbol", no_argument, NULL, NOTBOL},
    {"noteol", no_argument, NULL, NOTEOL},
    {"help", no_argument, NULL, 'h'},
    {NULL, 0, NULL, 0}
};

static void usage(FILE *out, const char *name)
{
    fprintf(out, "Usage: %s [OPTIONS] [--] PATTERN STRING\n", name);
    fputs("  -a, --all          find all non-overlapping matches\n"
          "  -b, --basic        basic regular expressions\n"
          "  -E, --extended     extended regular expressions (default)\n"
          "  -i, --ignore-case  ignore ASCII case\n"
          "  -n, --newline      search line by line\n"
          "  -q, --quiet        test for a match without printing offsets\n"
          "  -e, --escape BYTE  use BYTE instead of backslash in ERE\n"
          "      --minimal      prefer minimal matches\n"
          "      --notbol       suppress ^ at the subject start\n"
          "      --noteol       suppress $ at the subject end\n"
          "  -h, --help         show this help\n"
          "\nEach line gives the whole match and captures as (start,end) byte offsets.\n"
          "Ends are exclusive. An unmatched capture prints as (?,?).\n"
          "Exit status: 0 match, 1 no match, 2 error.\n", out);
}

static int regex_error(const char *operation, int code)
{
    const char *message = "matcher error";
    if (code == LIBREG_BADPAT)
        message = "invalid regular expression";
    else if (code == LIBREG_ESPACE)
        message = "out of memory";
    fprintf(stderr, "%s: %s (%d)\n", operation, message, code);
    return 2;
}

int main(int argc, char **argv)
{
    int cflags = LIBREG_EXTENDED, eflags = 0, escape = 0;
    int all = 0, quiet = 0, option;

    while ((option = getopt_long(argc, argv, "+abEe:ihnq", options, NULL)) != -1) {
        switch (option) {
        case 'a': all = 1; break;
        case 'b': cflags &= ~LIBREG_EXTENDED; break;
        case 'E': cflags |= LIBREG_EXTENDED; break;
        case 'e':
            if (!optarg[0] || optarg[1]) {
                fputs("--escape requires exactly one byte\n", stderr);
                return 2;
            }
            escape = (unsigned char)optarg[0];
            break;
        case 'i': cflags |= LIBREG_ICASE; break;
        case 'n': cflags |= LIBREG_NEWLINE; break;
        case 'q': quiet = 1; break;
        case MINIMAL: cflags |= LIBREG_MINIMAL; break;
        case NOTBOL: eflags |= LIBREG_NOTBOL; break;
        case NOTEOL: eflags |= LIBREG_NOTEOL; break;
        case 'h': usage(stdout, argv[0]); return 0;
        default: usage(stderr, argv[0]); return 2;
        }
    }
    if (argc - optind != 2 || (all && quiet)) {
        usage(stderr, argv[0]);
        return 2;
    }
    if (escape && !(cflags & LIBREG_EXTENDED)) {
        fputs("--escape requires extended syntax\n", stderr);
        return 2;
    }

    char *subject = argv[optind + 1];
    libregexp_t regex = {0};
    int rc = libregcomp(&regex, argv[optind], cflags | LIBREG_ALTEXC(escape));
    if (rc)
        return regex_error("pattern", rc);

    size_t count = regex.re_nsub + 1;
    /* Supply storage for every capture, including in quiet mode. The engine
       uses these slots for backreferences and uses ten slots internally. */
    size_t slots = count < 10 ? 10 : count;
    libre_match_t *matches = calloc(slots, sizeof(*matches));
    int status = 1;
    if (!matches) {
        perror("calloc");
        status = 2;
        goto done;
    }

    for (char *line = subject;;) {
        /* Search individual lines so libregexec never rebases an absent
           capture's -1 offsets when it advances to a later line. */
        char *newline = (cflags & LIBREG_NEWLINE) ? strchr(line, '\n') : NULL;
        if (newline)
            *newline = '\0';
        size_t length = strlen(line);
        for (size_t offset = 0;;) {
            int flags = eflags;
            if (line != subject)
                flags &= ~LIBREG_NOTBOL;
            if (offset)
                flags |= LIBREG_NOTBOL;
            if (newline)
                flags &= ~LIBREG_NOTEOL;

            rc = libregexec(&regex, line + offset, slots, matches, flags);
            if (rc == LIBREG_NOTMATCH)
                break;
            if (rc) {
                status = regex_error("match", rc);
                break;
            }
            if (matches[0].rm_so < 0 || matches[0].rm_eo < matches[0].rm_so ||
                (uintmax_t)matches[0].rm_eo > length - offset) {
                fputs("matcher returned an invalid span\n", stderr);
                status = 2;
                break;
            }
            status = 0;
            if (!quiet) {
                uintmax_t base = (size_t)(line - subject) + offset;
                for (size_t i = 0; i < count; i++) {
                    if (matches[i].rm_so < 0)
                        fputs("(?,?)", stdout);
                    else
                        printf("(%ju,%ju)", base + (uintmax_t)matches[i].rm_so,
                               base + (uintmax_t)matches[i].rm_eo);
                }
                putchar('\n');
            }
            if (!all)
                break;
            offset += (size_t)matches[0].rm_eo;
            if (matches[0].rm_so == matches[0].rm_eo) {
                if (offset == length)
                    break;
                ++offset;
            }
        }
        if (newline)
            *newline = '\n';
        if (!newline || status == 2 || (status == 0 && !all))
            break;
        line = newline + 1;
    }

done:
    free(matches);
    libregfree(&regex);
    if (fflush(stdout) == EOF)
        status = 2;
    return status;
}

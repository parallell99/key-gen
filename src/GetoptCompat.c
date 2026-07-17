#include "keygen/GetoptCompat.h"

#include <stddef.h>
#include <string.h>

char* optarg = NULL;
int optind = 1;

static const char* nextShortOption = NULL;

static int parseLongOption(char* argument,
                           const struct option* longopts,
                           int* longindex)
{
    char* const equals = strchr(argument, '=');
    const size_t nameLength = (equals == NULL)
                                  ? strlen(argument)
                                  : (size_t) (equals - argument);

    for (int index = 0; longopts[index].name != NULL; ++index)
    {
        const struct option* const current = &longopts[index];
        if (strlen(current->name) != nameLength ||
            strncmp(current->name, argument, nameLength) != 0)
        {
            continue;
        }

        if (longindex != NULL)
        {
            *longindex = index;
        }

        if (current->has_arg == required_argument)
        {
            if (equals != NULL)
            {
                optarg = equals + 1;
            }
            else
            {
                return ':';
            }
        }
        else if (equals != NULL)
        {
            return '?';
        }

        if (current->flag != NULL)
        {
            *current->flag = current->val;
            return 0;
        }
        return current->val;
    }

    return '?';
}

int getopt_long(int argc,
                char* const argv[],
                const char* optstring,
                const struct option* longopts,
                int* longindex)
{
    optarg = NULL;

    if (optind <= 0)
    {
        optind = 1;
        nextShortOption = NULL;
    }

    if (nextShortOption == NULL || *nextShortOption == '\0')
    {
        if (optind >= argc)
        {
            return -1;
        }

        char* const argument = argv[optind];
        if (strcmp(argument, "--") == 0)
        {
            ++optind;
            return -1;
        }
        if (argument[0] != '-' || argument[1] == '\0')
        {
            return -1;
        }
        if (argument[1] == '-')
        {
            ++optind;
            const int result = parseLongOption(argument + 2, longopts, longindex);
            if (result == ':' && optind < argc)
            {
                optarg = argv[optind++];
                const size_t optionIndex = (size_t) ((longindex != NULL) ? *longindex : 0);
                return longopts[optionIndex].val;
            }
            return (result == ':') ? '?' : result;
        }

        nextShortOption = argument + 1;
        ++optind;
    }

    const int optionCharacter = (unsigned char) *nextShortOption++;
    const char* const definition = strchr(optstring, optionCharacter);
    if (definition == NULL)
    {
        return '?';
    }

    if (definition[1] == ':')
    {
        if (*nextShortOption != '\0')
        {
            optarg = (char*) nextShortOption;
            nextShortOption = NULL;
        }
        else if (optind < argc)
        {
            optarg = argv[optind++];
            nextShortOption = NULL;
        }
        else
        {
            nextShortOption = NULL;
            return '?';
        }
    }

    return optionCharacter;
}

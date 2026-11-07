/*
 * TODO: Implement these
 * 2. Stack
 * 3. Queue
 * 4. Dynamic Array
 * 5. Linked Lists
 * 6. FS abstractions
 * 7. Multi-Threading/Processing abstractions
 * 8. Error handling abstraction
 */

#include "cutil.h"

// Returns the version structure by value
Version get_version() {
    Version v = {.major = CUTIL_VERSION_MAJOR,
                 .minor = CUTIL_VERSION_MINOR,
                 .patch = CUTIL_VERSION_PATCH};
    return v;
}

// Returns: 1 if v1 > v2, -1 if v1 < v2, 0 if equal
int compare_version(Version v1, Version v2) {
    if (v1.major != v2.major)
        return (v1.major > v2.major) ? 1 : -1;
    if (v1.minor != v2.minor)
        return (v1.minor > v2.minor) ? 1 : -1;
    if (v1.patch != v2.patch)
        return (v1.patch > v2.patch) ? 1 : -1;
    return 0;
}

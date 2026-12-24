#ifndef SC_RESOURCE_H
#define SC_RESOURCE_H

#include <stddef.h>
#include <snowcrash/instance.h>

typedef void* ScResourceHandle;

typedef int(*ScResourceDeleter)(struct ScInstance *instance, ScResourceHandle handle);
typedef int(*ScResourceConstructor)(struct ScInstance *instance, ScResourceHandle *handle);

enum ScResourceType : size_t {
    SC_RESOURCE_TYPE_UNKNOWN = 0,
    SC_RESOURCE_TYPE_IMAGE = 1,
    SC_RESOURCE_TYPE_JSON = 2,
    SC_RESOURCE_TYPE_DLL = 3,
};

/**
 * @brief anything that holds data and can be used by the engine
 */
struct ScResource {
    size_t size;
    enum ScResourceType resource_type;

    ScResourceHandle handle;

    ScResourceDeleter deleter;
    ScResourceConstructor constructor;
};

void scConstructResource(struct ScInstance *instance, struct ScResource *handle);
void scDestructResource(struct ScInstance *instance, struct ScResource *handle);

#endif
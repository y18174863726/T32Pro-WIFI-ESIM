#ifndef MXU_V1V_RUNTIME_H
#define MXU_V1V_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MxuV1VRuntime MxuV1VRuntime;

MxuV1VRuntime *mxuV1VRuntimeCreate(const char *symbol_name,
                                   size_t workspace_size);
MxuV1VRuntime *mxuV1VRuntimeCreateExternal(const char *symbol_name,
                                           void *workspace_vaddr,
                                           uintptr_t workspace_phys,
                                           size_t workspace_size);
void mxuV1VRuntimeDestroy(MxuV1VRuntime *runtime);
void *mxuV1VRuntimeWorkspace(MxuV1VRuntime *runtime);
uintptr_t mxuV1VRuntimeWorkspacePhys(const MxuV1VRuntime *runtime);
size_t mxuV1VRuntimeWorkspaceSize(const MxuV1VRuntime *runtime);
int mxuV1VRuntimeSubmit(MxuV1VRuntime *runtime);

#ifdef __cplusplus
}
#endif

#endif

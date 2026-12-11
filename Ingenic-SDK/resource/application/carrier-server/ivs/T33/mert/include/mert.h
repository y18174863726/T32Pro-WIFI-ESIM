#ifndef MERT_H
#define MERT_H

#include "mert_config.h"

#ifdef __cplusplus
extern "C" {
#endif

MERT_API mert_context_t *mert_context_create(const mert_config_t *config);
MERT_API int mert_context_get_config(const mert_context_t *context,
                                     mert_config_t *config);
MERT_API void mert_context_destroy(mert_context_t *context);

/* create selects pipeline type; init loads model and allocates runtime resources. */
MERT_API mert_pipeline_t *mert_pipeline_create(mert_context_t *context,
                                               mert_pipeline_type_t pipeline_type);
MERT_API int mert_pipeline_set_config(mert_pipeline_t *pipeline,
                                      const mert_pipeline_config_t *config);
MERT_API int mert_pipeline_get_config(const mert_pipeline_t *pipeline,
                                      mert_pipeline_config_t *config);

MERT_API int mert_pipeline_init(mert_pipeline_t *pipeline);
MERT_API int mert_pipeline_deinit(mert_pipeline_t *pipeline);
MERT_API void mert_pipeline_destroy(mert_pipeline_t *pipeline);

/* Call after mert_pipeline_init(). */
MERT_API int mert_pipeline_set_module_param(mert_pipeline_t *pipeline,
                                            mert_module_id_t module,
                                            const void *param,
                                            size_t param_size);
MERT_API int mert_pipeline_get_module_param(const mert_pipeline_t *pipeline,
                                            mert_module_id_t module,
                                            void *param,
                                            size_t param_size);

MERT_API int mert_duplex_pipeline_process(mert_pipeline_t *pipeline,
                                          const mert_frame_t *capture,
                                          const mert_frame_t *render,
                                          mert_frame_t *output);
MERT_API int mert_record_pipeline_process(mert_pipeline_t *pipeline,
                                          const mert_frame_t *input,
                                          mert_frame_t *output);
MERT_API int mert_playback_pipeline_process(mert_pipeline_t *pipeline,
                                            const mert_frame_t *input,
                                            mert_frame_t *output);

MERT_API int mert_get_default_pipeline(mert_pipeline_type_t pipeline_type,
                                       mert_pipeline_config_t *config);

#ifdef __cplusplus
}
#endif

#endif

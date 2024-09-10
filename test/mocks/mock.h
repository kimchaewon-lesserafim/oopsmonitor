#ifndef __MOCK_H__
#define __MOCK_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <amxc/amxc.h>
#include <filetransfer/filetransfer.h>
#include <amxp/amxp.h>
#include <amxd/amxd_types.h>
#include <amxb/amxb.h>
#include <amxm/amxm.h>
#include <sys/stat.h>

int __wrap_amxm_execute_function(const char* const shared_object_name,
                                 const char* const module_name,
                                 const char* const func_name,
                                 amxc_var_t* args,
                                 amxc_var_t* ret);

int __wrap_amxm_so_open(amxm_shared_object_t** so,
                        const char* shared_object_name,
                        const char* const path_to_so);

int __wrap_amxb_call(amxb_bus_ctx_t* const bus_ctx, const char* object, const char* method, amxc_var_t* args, amxc_var_t* ret, int timeout);

int __real_mkdir(const char* path, mode_t mode);
int __wrap_mkdir(const char* path, mode_t mode);

int __wrap_stat(const char* path, struct stat* buf);
int __real_stat(const char* path, struct stat* buf);

int __wrap_remove(const char* pathname);
int __real_remove(const char* pathname);

int __wrap_open(const char* path, int oflag, va_list ap);
int __real_open(const char* path, int oflag, va_list ap);

int __wrap_ftx_request_send(ftx_request_t* req);

int __wrap_ftx_request_set_target_file(ftx_request_t* request, const char* file_path);

int __wrap_ftx_request_set_http_multipart_form_data(ftx_request_t* request,
                                                    const char* const part_name,
                                                    const char* const part_filename,
                                                    const char* const mime_type);

#ifdef __cplusplus
}
#endif

#endif // __MOCK_H__

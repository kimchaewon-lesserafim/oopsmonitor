#include "mock.h"
#include "oopsmonitor_priv.h"

#include <amxc/amxc_macros.h>
#include <string.h>
#include <setjmp.h>
#include <cmocka.h>

int __wrap_amxm_execute_function(UNUSED const char* const shared_object_name,
                                 UNUSED const char* const module_name,
                                 const char* const func_name,
                                 UNUSED amxc_var_t* args,
                                 amxc_var_t* ret) {
    if((NULL != func_name) && (0 == strcmp(func_name, "get_process_ID"))) {
        amxc_var_add_key(cstring_t, ret, "process", "MOCKPROCESS");
        return 0;
    } else if((NULL != func_name) && (0 == strcmp(func_name, "get_last_instruction"))) {
        amxc_var_add_key(cstring_t, ret, "lastinstr", "mock_LR.part.11+0x42/0x42\n");
        return 0;
    } else if((NULL != func_name) && (0 == strcmp(func_name, "get_reason"))) {
        amxc_var_add_key(cstring_t, ret, "reason", "Reason is kernel NULL pointer dereference\n");
        return 0;
    } else if((NULL != func_name) && (0 == strcmp(func_name, "get_useful_log"))) {
        amxc_var_add_key(cstring_t, ret, "useful_log", "useful_log");
        return 0;
    }
    return 0;
}

int __wrap_amxm_so_open(UNUSED amxm_shared_object_t** so, UNUSED const char* shared_object_name, UNUSED const char* const path_to_so) {
    return 0;
}

int __wrap_amxb_call(UNUSED amxb_bus_ctx_t* const bus_ctx,
                     const char* object,
                     const char* method,
                     UNUSED amxc_var_t* args,
                     UNUSED amxc_var_t* ret,
                     UNUSED int timeout) {
    check_expected_ptr(object);
    check_expected_ptr(method);
    return 0;
}

static char* get_mocked_path(const char* path) {
    char* changed_path = NULL;
    amxc_string_t mocked_path;

    assert_non_null(path);
    amxc_string_init(&mocked_path, 0);
    amxc_string_setf(&mocked_path, "%s", path);
    amxc_string_replace(&mocked_path, "/data/oops", "mock_oopses", 1);
    changed_path = amxc_string_take_buffer(&mocked_path);

    amxc_string_clean(&mocked_path);
    return changed_path;
}

int __wrap_mkdir(const char* path, mode_t mode) {
    int res = -1;
    char* mocked_path = get_mocked_path(path);
    res = __real_mkdir(mocked_path, mode);

    free(mocked_path);
    return res;
}

int __wrap_stat(const char* path, struct stat* buf) {
    int res = -1;
    char* mocked_path = get_mocked_path(path);
    res = __real_stat(mocked_path, buf);

    free(mocked_path);
    return res;
}

int __wrap_remove(const char* pathname) {
    int res = -1;
    char* mocked_path = get_mocked_path(pathname);
    res = __real_remove(mocked_path);

    free(mocked_path);
    return res;
}

int __wrap_open(const char* path, int oflag, va_list ap) {
    int res = -1;
    char* mocked_path = get_mocked_path(path);
    res = __real_open(mocked_path, oflag, ap);

    free(mocked_path);
    return res;
}

int __wrap_ftx_request_send(ftx_request_t* req) {
    upload_cb(req, NULL);
    return 0;
}

int __wrap_ftx_request_set_target_file(UNUSED ftx_request_t* request, const char* file_path) {
    check_expected_ptr(file_path);
    return 0;
}

int __wrap_ftx_request_set_http_multipart_form_data(UNUSED ftx_request_t* request,
                                                    const char* const part_name,
                                                    const char* const part_filename,
                                                    const char* const mime_type) {
    assert_string_equal(part_name, "file");
    assert_string_equal(mime_type, "application/octet-stream");
    check_expected_ptr(part_filename);
    return 0;
}
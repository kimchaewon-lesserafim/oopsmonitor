/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2023 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/
#include "oopsmonitor_priv.h"
#include <errno.h>
#include <libgen.h>

#define ME DEFAULT_TRACE_ZONE_NAME

static amxd_status_t rm_oops_instances(amxd_object_t* root_object) {
    amxd_object_t* oopses = NULL;
    amxd_object_t* oops = NULL;
    amxd_trans_t transaction;
    amxd_status_t retval = amxd_status_unknown_error;

    when_null(root_object, exit);
    oopses = amxd_object_get_child(root_object, "KernelFault");
    when_null(oopses, exit);
    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, oopses);
    amxd_object_iterate(instance, it_oops, oopses) {
        oops = amxc_container_of(it_oops, amxd_object_t, it);
        amxd_trans_del_inst(&transaction, amxd_object_get_index(oops), NULL);
    }
    retval = amxd_trans_apply(&transaction, get_dm());
    amxd_trans_clean(&transaction);
exit:
    return retval;
}

amxd_status_t _RemoveAllKernelFaults(amxd_object_t* root_object,
                                     UNUSED amxd_function_t* func,
                                     UNUSED amxc_var_t* args,
                                     UNUSED amxc_var_t* ret) {
    amxd_status_t retval = amxd_status_unknown_error;
    const char* store_path = NULL;
    when_null(root_object, exit);

    store_path = GET_CHAR(amxd_object_get_param_value(root_object, "StoragePath"), NULL);
    when_null_trace(store_path, exit, ERROR, "Failed to retrieve path of the stored oopses directory");

    retval = rm_oops_instances(root_object);
    when_failed_trace(retval, exit, ERROR, "Failed to remove Oops instances from datamodel");

exit:
    return retval;
}

amxd_status_t _Remove(UNUSED amxd_object_t* root_object,
                      UNUSED amxd_function_t* func,
                      UNUSED amxc_var_t* args,
                      UNUSED amxc_var_t* ret) {
    return amxd_status_function_not_implemented;
}

amxd_status_t _Upload(UNUSED amxd_object_t* root_object,
                      UNUSED amxd_function_t* func,
                      UNUSED amxc_var_t* args,
                      UNUSED amxc_var_t* ret) {
    return amxd_status_function_not_implemented;
}

static int mkpath(char* dir, mode_t mode) {
    struct stat sb;

    if(!dir) {
        errno = EINVAL;
        return 1;
    }

    if(!stat(dir, &sb)) {
        return 0;
    }

    mkpath(dirname(strdupa(dir)), mode);

    return mkdir(dir, mode);
}

static bool create_store_dir(void) {
    bool retval = false;
    struct stat sb = {0};
    const char* dir_path = GET_CHAR(amxd_object_get_param_value(get_root_object(), "StoragePath"), NULL);

    when_null_trace(dir_path, exit, ERROR, "Can't create directory because StorePath is empty");
    if(stat(dir_path, &sb) != 0) {
        when_false_trace(mkpath((char*) dir_path, 0755) == 0, exit, ERROR, "Failed to create directory: %s", strerror(errno));
    } else {
        when_true_trace(S_ISDIR(sb.st_mode) == 0, exit, ERROR, "Failed StorePath is not a directory");
    }
    retval = true;
exit:
    return retval;
}

void _oops_app_start(UNUSED const char* const sig_name,
                     UNUSED const amxc_var_t* const data,
                     UNUSED void* const priv) {
    const char* path_s = NULL;
    struct stat sb = {0};
    amxc_var_t* oops_path = amxo_parser_get_config(get_parser(), "ramoops_path");

    when_null_trace(oops_path, exit, ERROR,
                    "Failed to retrieve oops directory path");
    when_false(create_store_dir(), exit);
    path_s = amxc_var_constcast(cstring_t, oops_path);
    if((path_s != NULL) && (stat(path_s, &sb) == 0) && S_ISDIR(sb.st_mode)) {
        scan_oops_dir(path_s);
    }
exit:
    return;
}

void _oops_instance_removed(UNUSED const char* const event_name,
                            const amxc_var_t* const event_data,
                            UNUSED void* const priv) {
    const char* file_name = NULL;
    char* file_path = NULL;
    amxc_var_t* params = GET_ARG(event_data, "parameters");
    const char* store_path = GET_CHAR(amxd_object_get_param_value(get_root_object(), "StoragePath"), NULL);
    int rv = 0;

    when_null(store_path, exit);
    when_null(params, exit);

    file_name = GET_CHAR(params, "FaultLocation");
    when_null(file_name, exit);

    rv = asprintf(&file_path, "%s/%s", store_path, file_name);
    when_true(rv == -1, exit);
    when_true_trace(remove(file_path) != 0, exit, ERROR, "Failed to remove file %s", file_path);

exit:
    free(file_path);
    return;
}
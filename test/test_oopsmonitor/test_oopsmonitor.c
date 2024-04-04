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

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxc/amxc_macros.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_parameter.h>
#include <amxd/amxd_transaction.h>

#include <amxo/amxo.h>
#include <amxm/amxm.h>

#include "test_oopsmonitor.h"
#include "oopsmonitor_priv.h"

static const char* odl_defs = "test.odl";


static amxd_dm_t dm;
static amxo_parser_t parser;

int __wrap_amxm_execute_function(const char* const shared_object_name,
                                 const char* const module_name,
                                 const char* const func_name,
                                 amxc_var_t* args,
                                 amxc_var_t* ret);

int __wrap_amxm_so_open(amxm_shared_object_t** so, const char* shared_object_name, const char* const path_to_so);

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

static void handle_events(void) {
    printf("Handling events ");
    while(amxp_signal_read() == 0) {
        printf(".");
    }
    printf("\n");
}

static void mkmockdir(const char* path) {
    struct stat st = {0};

    if(stat(path, &st) == -1) {
        mkdir(path, 0755);
    }
}

static void rmmockdir(const char* path) {
    struct stat st = {0};

    if(stat(path, &st) == 0) {
        remove(path);
    }
}

static int count_files(const char* dir_path) {
    DIR* dir_ptr = NULL;
    struct dirent* direntp;
    int count = 0;

    dir_ptr = opendir(dir_path);
    when_null(dir_ptr, exit);
    direntp = readdir(dir_ptr);
    while(direntp != NULL) {
        if((strcmp(direntp->d_name, ".") != 0) &&
           (strcmp(direntp->d_name, "..") != 0)) {
            count++;
        }

        direntp = readdir(dir_ptr);
    }
    closedir(dir_ptr);
exit:
    return count;
}

int test_setup(UNUSED void** state) {
    amxd_object_t* root_obj = NULL;

    assert_int_equal(amxd_dm_init(&dm), amxd_status_ok);
    assert_int_equal(amxo_parser_init(&parser), 0);
    root_obj = amxd_dm_get_root(&dm);
    assert_non_null(root_obj);
    assert_int_equal(amxo_resolver_ftab_add(&parser, "oops_instance_removed", AMXO_FUNC(_oops_instance_removed)), 0);
    assert_int_equal(amxo_parser_parse_file(&parser, odl_defs, root_obj), 0);
    mkmockdir("../mocks/mock_oopses/");
    mkmockdir("../mocks/mock_ext/");
    handle_events();

    return 0;
}

int test_teardown(UNUSED void** state) {
    amxo_parser_clean(&parser);
    amxd_dm_clean(&dm);
    return 0;
}

void test_can_start_plugin(UNUSED void** state) {
    assert_int_equal(_oopsmonitor_main(0, &dm, &parser), 0);

    assert_non_null(get_dm());
    assert_ptr_equal(get_dm(), &dm);

    assert_non_null(get_parser());
    assert_ptr_equal(get_parser(), &parser);

    assert_non_null(get_object("KernelFaults."));
}

void test_can_stop_plugin(UNUSED void** state) {
    assert_int_equal(_oopsmonitor_main(1, &dm, &parser), 0);
    rmmockdir("../mocks/mock_oopses/");
    rmmockdir("../mocks/mock_ext/");
    assert_null(get_dm());
    assert_null(get_parser());
}

void test_instance_deleted(UNUSED void** state) {
    dmesg_info_t dmesg_info = {0};
    amxd_object_t* root_object = get_root_object();
    amxd_trans_t trans;
    int nb_before = 0;
    char* process_name = "Proc A";
    char* lr_name = "LR B";
    char* reason = "Reason C";

    dmesg_info.reason = reason;
    dmesg_info.process = process_name;
    dmesg_info.lastinstr = lr_name;
    dmesg_info.time.tm_year = 120;
    dmesg_info.time.tm_mon = 1;
    dmesg_info.time.tm_mday = 5;

    assert_int_equal(amxd_trans_init(&trans), 0);
    assert_int_equal(amxd_object_get_value(uint32_t, root_object, "KernelFaultNumberOfEntries", NULL), 1);
    copy("../mocks/mock_dmesg", "../mocks/mock_oopses/dmesg-ramoops-42", false);

    amxd_trans_select_object(&trans, root_object);
    assert_int_equal(0, oops_add_instance(&trans, &dmesg_info, "dmesg-ramoops-42"));
    amxd_object_set_cstring_t(root_object, "StoragePath", "../mocks/mock_oopses/");
    assert_int_equal(amxd_trans_apply(&trans, get_dm()), 0);
    amxd_trans_clean(&trans);
    handle_events();

    assert_int_equal(count_files("../mocks/mock_oopses/"), 1);
    nb_before = amxd_object_get_value(uint32_t, root_object, "KernelFaultNumberOfEntries", NULL);
    assert_int_not_equal(nb_before, 0);

    amxd_trans_select_object(&trans, root_object);
    amxd_trans_select_pathf(&trans, ".KernelFault");
    amxd_trans_del_inst(&trans, 2, NULL);
    assert_int_equal(amxd_trans_apply(&trans, get_dm()), 0);
    handle_events();

    assert_int_equal(amxd_object_get_value(uint32_t, root_object, "KernelFaultNumberOfEntries", NULL), nb_before - 1);
    assert_int_equal(count_files("../mocks/mock_oopses/"), 0);
    amxd_trans_clean(&trans);
}

// WARNING: this test depends on test_add_instance to create Oops instance with Filename="dmesg-ramoops-0");
void test_removeoops(UNUSED void** state) {
    dmesg_info_t dmesg_info = {0};
    amxd_object_t* root_object = get_root_object();
    amxd_trans_t trans;
    char* process_name = "Proc A";
    char* lr_name = "LR B";
    char* reason = "Reason C";

    dmesg_info.reason = reason;
    dmesg_info.process = process_name;
    dmesg_info.lastinstr = lr_name;
    dmesg_info.time.tm_year = 120;
    dmesg_info.time.tm_mon = 1;
    dmesg_info.time.tm_mday = 5;
    copy("../mocks/mock_dmesg", "../mocks/mock_oopses/dmesg-ramoops-0", false);
    copy("../mocks/mock_dmesg", "../mocks/mock_oopses/dmesg-ramoops-1", false);

    amxd_trans_init(&trans);
    amxd_trans_select_object(&trans, root_object);
    assert_int_equal(0, oops_add_instance(&trans, &dmesg_info, "dmesg-ramoops-1"));
    amxd_object_set_cstring_t(root_object, "StoragePath", "../mocks/mock_oopses/");
    assert_int_equal(amxd_trans_apply(&trans, get_dm()), 0);
    amxd_trans_clean(&trans);
    handle_events();

    assert_int_equal(count_files("../mocks/mock_oopses/"), 2);
    assert_int_equal(amxd_object_get_value(uint32_t, root_object, "KernelFaultNumberOfEntries", NULL), 2);
    _RemoveAllKernelFaults(root_object, NULL, NULL, NULL);
    handle_events();

    assert_int_equal(count_files("../mocks/mock_oopses/"), 0);
    assert_int_equal(amxd_object_get_value(uint32_t, root_object, "KernelFaultNumberOfEntries", NULL), 0);
}

void test_parse_file(UNUSED void** state) {
    dmesg_info_t dmesg_info = {0};
    copy("../mocks/mock_dmesg", "../mocks/mock_oopses/dmesg-ramoops-0", false);
    assert_int_equal(0, dmesg_parse_file("../mocks/mock_oopses/dmesg-ramoops-0", &dmesg_info));
    assert_int_equal(strcmp(dmesg_info.reason, "Reason is kernel NULL pointer dereference\n"), 0);
    assert_int_equal(strcmp(dmesg_info.process, "MOCKPROCESS"), 0);
    assert_int_equal(strcmp(dmesg_info.lastinstr, "mock_LR.part.11+0x42/0x42\n"), 0);
    free(dmesg_info.reason);
    free(dmesg_info.process);
    free(dmesg_info.lastinstr);
}

void test_add_instance(UNUSED void** state) {
    dmesg_info_t dmesg_info = {0};
    amxd_object_t* root_object = NULL;
    amxd_object_t* oops_instance = NULL;
    amxd_trans_t trans;
    amxc_ts_t* time_ts = NULL;
    struct tm tm_instance;
    char* process_name = "Proc A";
    char* lr_name = "LR B";
    char* reason = "Reason C";

    dmesg_info.reason = reason;
    dmesg_info.process = process_name;
    dmesg_info.lastinstr = lr_name;
    dmesg_info.time.tm_year = 120;
    dmesg_info.time.tm_mon = 1;
    dmesg_info.time.tm_mday = 5;

    root_object = get_object("KernelFaults.");
    assert_non_null(root_object);
    assert_int_equal(0, amxd_object_get_value(uint32_t, root_object, "KernelFaultNumberOfEntries", NULL));

    amxd_trans_init(&trans);
    amxd_trans_select_object(&trans, root_object);
    assert_int_equal(0, oops_add_instance(&trans, &dmesg_info, "dmesg-ramoops-0"));
    assert_int_equal(amxd_trans_apply(&trans, get_dm()), 0);
    amxd_trans_clean(&trans);
    handle_events();

    oops_instance = get_object("KernelFaults.KernelFault.1.");
    assert_non_null(oops_instance);
    assert_int_equal(strcmp(process_name, GET_CHAR(amxd_object_get_param_value(oops_instance, "ProcessName"), NULL)), 0);
    assert_int_equal(strcmp(lr_name, GET_CHAR(amxd_object_get_param_value(oops_instance, "LastInstruction"), NULL)), 0);
    assert_int_equal(strcmp(reason, GET_CHAR(amxd_object_get_param_value(oops_instance, "Reason"), NULL)), 0);
    assert_int_equal(strcmp("dmesg-ramoops-0", GET_CHAR(amxd_object_get_param_value(oops_instance, "FaultLocation"), NULL)), 0);
    time_ts = amxd_object_get_value(amxc_ts_t, oops_instance, "TimeStamp", NULL);
    assert_non_null(time_ts);
    assert_true(amxc_ts_is_valid(time_ts));
    assert_int_equal(0, amxc_ts_to_tm_utc(time_ts, &tm_instance));
    assert_int_equal(120, tm_instance.tm_year);
    assert_int_equal(1, tm_instance.tm_mon);
    assert_int_equal(5, tm_instance.tm_mday);
    free(time_ts);
}

void test_scan_dir(UNUSED void** state) {
    amxd_object_t* root_object = get_root_object();
    amxd_object_set_cstring_t(root_object, "StoragePath", "../mocks/mock_oopses/");
    copy("../mocks/mock_dmesg", "../mocks/mock_ext/dmesg-ramoops-12", false);
    copy("../mocks/mock_dmesg", "../mocks/mock_ext/dmesg-ramoops-13", false);

    assert_int_equal(count_files("../mocks/mock_oopses/"), 0);
    assert_int_equal(count_files("../mocks/mock_ext/"), 2);
    assert_int_equal(amxd_object_get_value(uint32_t, root_object, "KernelFaultNumberOfEntries", NULL), 0);
    scan_oops_dir("../mocks/mock_ext/");
    handle_events();
    assert_int_equal(amxd_object_get_value(uint32_t, root_object, "KernelFaultNumberOfEntries", NULL), 2);
    assert_int_equal(count_files("../mocks/mock_oopses/"), 2);
    assert_int_equal(count_files("../mocks/mock_ext/"), 0);
    _RemoveAllKernelFaults(root_object, NULL, NULL, NULL);
    handle_events();
}
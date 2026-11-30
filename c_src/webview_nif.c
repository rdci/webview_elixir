/*
 * Copyright (c) 2026, webview_elixir contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 * 
 * 	http://www.apache.org/licenses/LICENSE-2.0
 * 	
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifdef __APPLE__
#define __DARWIN__
#endif

#include <erl_nif.h>
#include <erl_drv_nif.h>
#include <erl_driver.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdatomic.h>

#include <unistd.h>
#include <time.h>

#include "webview/webview.h"

#if defined(__linux__)

#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>

#include <errno.h>
#include <limits.h>

#endif

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

typedef struct {
	int enable_debug;
	void * window_handle;
} CreateParams ;

static void * create_webview(CreateParams *params) {
	return webview_create(params->enable_debug, params->window_handle);
}

typedef struct {
	webview_t w;
} RefParam;

static void * run(RefParam *param) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_run(param->w);
	return retval;
}

static void * destroy(RefParam *param) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_destroy(param->w);
	return retval;
}

static void * terminate(RefParam *param) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_terminate(param->w);
	return retval;
}

typedef struct {
	webview_t w;
	const char * title;
} SetTitleParams ;

static void * set_title(SetTitleParams *params) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_set_title(params->w, params->title);
	return retval;
}

typedef struct {
	webview_t w;
	int width;
	int height;
	webview_hint_t flags;
} SetSizeParams ;

static void * set_size(SetSizeParams *params) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_set_size(params->w, params->width, params->height, params->flags);
	return retval;
}

typedef struct {
	webview_t w;
	const char * string;
} SetHTMLParams ;

static void * set_html(SetHTMLParams *params) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_set_html(params->w, params->string);
	return retval;
}

typedef struct {
	webview_t w;
	const char * url;
} NavigateParams ;

static void * navigate(NavigateParams *params) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_navigate(params->w, params->url);
	return retval;
}

typedef struct {
	webview_t w;
	const char * code;
} InitEvalParams ;

static void * init(InitEvalParams *params) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_init(params->w, params->code);
	return retval;
}

static void * get_window(RefParam *param) {
	return webview_get_window(param->w);
}

typedef struct {
	webview_t w;
	webview_native_handle_kind_t flag;
} GetNativeHandleParams ;

static void * get_native_handle(GetNativeHandleParams *params) {
	void * handle = webview_get_native_handle(params->w, params->flag);
	
	enif_free(params);
	return handle;
}

static void * eval(InitEvalParams *params) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_eval(params->w, params->code);
	return retval;
}

typedef struct {
	webview_t w;
	const char * name;
} UnbindParams ;

static void * unbind(UnbindParams *params) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_unbind(params->w, params->name);
	return retval;
}

typedef struct {
	webview_t w;
	const char * name;
	void * fun;
	void * arg;
} BindParams ;

static void * bind(BindParams *params) {
	webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
	*retval = webview_bind(params->w, params->name, params->fun, params->arg);
	return retval;
}

typedef struct {
	webview_t w;
	const char * id;
	int status;
	char * result;
} ReturnParams;

static void * return_webview(ReturnParams * params) {

	webview_return(params->w, params->id, params->status, params->result);

	enif_free((void *)params->id);
	enif_free((void *)params->result);
	enif_free(params);
	return NULL;
}

int returns_ref(void * func) {
	return func == (void*)create_webview || func == (void*)get_window || func == (void*)get_native_handle;
}

int returns_code(void * func) {
	return func == (void*)run || func == (void*)destroy || func == (void*)terminate ||
	  func == (void*)set_title || func == (void*)set_html || func == (void*)set_size ||
	  func == (void*)navigate || func == (void*)eval || func == (void*)init ||
	  func == (void*)bind || func == (void*)unbind;
}

struct Params {
	void *f;
	void *p;
};

typedef struct {
	void * ref;
	webview_error_t code;
	bool ret_ref;
} Result;


#if defined(__linux__)

static int params_write_fd[2];
static int params_read_fd[2];

int send_params(void * func, void * params) {
	struct Params par = {func, params};

	if (write(params_write_fd[1], (char*)&par, sizeof(struct Params)) < 0) {
		perror("send_params: write");
		return -1;
	}
	return 0;
}


int send_ref(void *ref) {
	Result result = {ref, 0, true};

	if (write(params_read_fd[1], (char*)&result, sizeof(Result)) < 0) {
		perror("send_ref: write");
		return -1;
	}
	return 0;
}

int send_res(webview_error_t * c) {
	Result result = {NULL, *c, false};
	
	if (write(params_read_fd[1], (char*)&result, sizeof(Result)) < 0) {
		perror("send_res: write");
		return -1;
	}
	enif_free(c);
	return 0;
}

int recv_params() {
	struct Params par;
	size_t msgsz = PIPE_BUF;
	char msgbuf[msgsz];

	if (read(params_write_fd[0], msgbuf, msgsz) < 0) {
		perror("recv_params: read");
		return -1;
	}
	memcpy(&par, msgbuf, sizeof(struct Params));

	void* (*func)(void*) = (void* (*)(void*))par.f;
	void *p = par.p;
	if (returns_ref(func)) {
		void *ref = func(p);
		send_ref(ref);
	} else if (returns_code(func)) {
		webview_error_t * ret_code = (webview_error_t*)func(p);
		send_res(ret_code);
	} else {
		printf("Error: %p\n", func);
		return -1;
	}
	return 0;
}


void recv_result(void ** ret) {
	int msgsz = PIPE_BUF;
	char msgbuf[msgsz];
	Result result;

	if (read(params_read_fd[0], msgbuf, msgsz) < 0) {
		perror("recv_result: read");
		return;
	}
	memcpy(&result, msgbuf, sizeof(Result));
	if (result.ret_ref) {
		*ret = result.ref;
	} else {
		webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
		*retval = result.code;
		*ret = retval;
	}
}


#endif

#if defined(_WIN32)

#define BUF_SZ 4096

static HANDLE pipeInRead, pipeInWrite;
static HANDLE pipeOutRead, pipeOutWrite;

int send_params(void * func, void * params) {
	struct Params par = {func, params};
	
	if (!WriteFile(pipeInWrite, (char*)&par, sizeof(struct Params), NULL, NULL)) {
		printf("error: send_params: %lu\n", GetLastError());
		return -1;
	}
	return 0;
}


int send_ref(void *ref) {
	Result result = {ref, 0, true};

	if (!WriteFile(pipeOutWrite, (char*)&result, sizeof(Result), NULL, NULL)) {
		printf("error: send_ref: %lu\n", GetLastError());
		return -1;
	}
	return 0;
}

int send_res(webview_error_t * c) {
	Result result = {NULL, *c, false};
	
	if (!WriteFile(pipeOutWrite, (char*)&result, sizeof(Result), NULL, NULL)) {
		printf("error: send_res: %lu\n", GetLastError());
		return -1;
	}
	enif_free(c);
	return 0;
}

int recv_params() {
	struct Params par;
	size_t msgsz = BUF_SZ;
	char msgbuf[msgsz];

	if (!ReadFile(pipeInRead, msgbuf, BUF_SZ, NULL, NULL)) {
		printf("error: recv_params: %lu\n", GetLastError());	
		return -1;
	}
	memcpy(&par, msgbuf, sizeof(struct Params));

	void* (*func)(void*) = (void* (*)(void*))par.f;
	void *p = par.p;
	if (returns_ref(func)) {
		void *ref = func(p);
		send_ref(ref);
	} else if (returns_code(func)) {
		webview_error_t * ret_code = (webview_error_t*)func(p);
		send_res(ret_code);
	} else {
		printf("Error: %p\n", func);
		return -1;
	}
	return 0;
}


void recv_result(void ** ret) {
	int msgsz = BUF_SZ;
	char msgbuf[msgsz];
	Result result;

	if (!ReadFile(pipeOutRead, msgbuf, BUF_SZ, NULL, NULL)) {
		printf("error: recv_result: %lu\n", GetLastError());	
		return;
	}

	memcpy(&result, msgbuf, sizeof(Result));
	if (result.ret_ref) {
		*ret = result.ref;
	} else {
		webview_error_t * retval = enif_alloc(sizeof(webview_error_t));
		*retval = result.code;
		*ret = retval;
	}
}

#endif

#if defined(__linux__) || defined(_WIN32)

static void* recv_params_loop(void *) {
	while (recv_params() >= 0) {
		continue;
	}
	return NULL;
}

int launch_params_thread() {
	ErlDrvTid thread_id;
	if (enif_thread_create("", &thread_id, recv_params_loop, NULL, NULL) != 0) {
		perror("enif_thread_create");
		return -1;
	}
	return 0;
}

#endif

void run_function(void* (*func)(void*), void * params, void ** ret);

typedef struct {
	ErlNifPid pid;
} BindArg;

#if defined(__DARWIN__)
#include <dispatch/dispatch.h>

static dispatch_queue_t queue;
#endif

void * custom_ex_binding(const char * id, const char * reqStr, void * arg) {

#if defined(__DARWIN__)

	char * ReqStr = malloc(strlen(reqStr)+1);
	char * Id = malloc(strlen(id)+1);
	void * Arg = malloc(sizeof(BindArg));
	
	if (ReqStr == NULL || Id == NULL || Arg == NULL) {
		perror("malloc");
		return NULL;
	}

	memcpy(Arg, arg, sizeof(BindArg));
	strcpy(ReqStr, reqStr);
	strcpy(Id, id);

	dispatch_async(queue, ^{
		ErlNifEnv *env = enif_alloc_env();

		ERL_NIF_TERM atom = enif_make_atom(env, "call");
		ERL_NIF_TERM str = enif_make_string(env, ReqStr, ERL_NIF_UTF8);
		ERL_NIF_TERM id_term = enif_make_string(env, Id, ERL_NIF_UTF8);

		ERL_NIF_TERM tup2 = enif_make_tuple(env, 2, id_term, str);
		ERL_NIF_TERM tup = enif_make_tuple(env, 2, atom, tup2);

		BindArg * bindarg = Arg;
		enif_send(env, &bindarg->pid, NULL, tup);

		enif_free_env(env);

		free(Arg);
		free(ReqStr);
		free(Id);
	});

#else
	ErlNifEnv *env = enif_alloc_env();
	ERL_NIF_TERM atom = enif_make_atom(env, "call");
	ERL_NIF_TERM str = enif_make_string(env, reqStr, ERL_NIF_UTF8);
	ERL_NIF_TERM id_term = enif_make_string(env, id, ERL_NIF_UTF8);
	
	ERL_NIF_TERM tup2 = enif_make_tuple(env, 2, id_term, str);
	ERL_NIF_TERM tup = enif_make_tuple(env, 2, atom, tup2);
	
	BindArg * bindarg = arg;
	enif_send(env, &bindarg->pid, NULL, tup);

	enif_free_env(env);
#endif
	return NULL;
}

static ErlDrvTid main_thread_id;
static ErlNifResourceType *WEBVIEW_RES_TYPE, *HANDLE_RES_TYPE;

_Atomic int webview_state;
_Atomic (void *) webview_ref;


static int load(ErlNifEnv *env, void ** private, ERL_NIF_TERM info) {
	int opts = ERL_NIF_RT_CREATE | ERL_NIF_RT_TAKEOVER;
	WEBVIEW_RES_TYPE = enif_open_resource_type(env, NULL, "webview_res", NULL, opts, NULL);
	HANDLE_RES_TYPE = enif_open_resource_type(env, NULL, "handle_res", NULL, opts, NULL);
	atomic_init(&webview_state, 0);
	atomic_init(&webview_ref, NULL);


#if defined(__linux__)

	if (pipe(params_write_fd) < 0 || pipe(params_read_fd) < 0) {
		perror("pipe");
		return -1;
	}

	if (launch_params_thread() < 0) return -1;
#elif defined(_WIN32)

	if (!CreatePipe(&pipeInRead, &pipeInWrite, NULL, 0) || !CreatePipe(&pipeOutRead, &pipeOutWrite, NULL, 0)) {
		DWORD error = GetLastError();
		printf("Error creating pipe: %lu\n", error);
		return -1;
	}

	if (launch_params_thread() < 0) return -1;

#elif defined(__DARWIN__)

	queue = dispatch_queue_create("", DISPATCH_QUEUE_SERIAL);
	
#endif
	return 0;
}

char * read_string(ErlNifEnv* env, const ERL_NIF_TERM arg) {
	unsigned int len = 0;
	char * buffer;
	if (enif_get_string_length(env, arg, &len, ERL_NIF_UTF8)) {
		buffer = enif_alloc(len+1);
		if (buffer == NULL) return NULL;
		if (enif_get_string(env, arg, buffer, len+1, ERL_NIF_UTF8)) {
			return buffer;
		}
	} 
	return NULL;
}

void run_function(void* (*func)(void*), void * params, void ** ret) {
#if defined(__DARWIN__)
	erl_drv_steal_main_thread(NULL, &main_thread_id, func, params, NULL);
	erl_drv_stolen_main_thread_join(main_thread_id, ret);
#elif defined(__linux__) || defined(_WIN32)
	send_params(func, params);
	recv_result(ret);
#endif
}

#define STATE_INITIAL	0
#define STATE_ACTIVE	1
#define STATE_RUNNING	2
#define STATE_COMPLETE	3

static ERL_NIF_TERM create_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	time_t t1 = time(NULL);
	time_t t2;
	while(atomic_load(&webview_state) != STATE_INITIAL) {
		t2 = time(NULL);
		if (difftime(t2, t1) > 0.5 && atomic_load(&webview_state) != STATE_INITIAL) {
			return enif_make_badarg(env);
		}
		usleep(5000);
	}
	webview_t w = NULL;
	CreateParams *params = enif_alloc(sizeof(CreateParams));

	params->enable_debug = 0;
	params->window_handle = NULL;

	if (!enif_get_int(env, argv[0], &params->enable_debug)) return enif_make_badarg(env);
	enif_get_resource(env, argv[1], WEBVIEW_RES_TYPE, &params->window_handle);

	run_function((void* (*)(void*))create_webview, params, &w);
	
	if (w == NULL) {
		return enif_make_atom(env, "nil");
	}
	atomic_store(&webview_ref, w);
	
	webview_t * webv_res = enif_alloc_resource(WEBVIEW_RES_TYPE, sizeof(webview_t));
	*webv_res = w;
	ERL_NIF_TERM term = enif_make_resource(env, webv_res);
	enif_release_resource(webv_res);
	enif_free(params);
	
	atomic_store(&webview_state, STATE_ACTIVE);
	
	return term;
}

static ERL_NIF_TERM run_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_ACTIVE) {
		return enif_make_badarg(env);
	}
	
	webview_t w = atomic_load(&webview_ref);
	webview_error_t *ret;
	RefParam *param = enif_alloc(sizeof(RefParam));
	param->w = w;

	atomic_store(&webview_state, STATE_RUNNING);
	
	run_function((void* (*)(void*))run, param, (void**)&ret);
	
	atomic_store(&webview_state, STATE_COMPLETE);

	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	enif_free(param);
	return term;
}

static ERL_NIF_TERM destroy_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	time_t t1 = time(NULL);
	time_t t2;
	while(atomic_load(&webview_state) != STATE_COMPLETE) {
		t2 = time(NULL);
		if (difftime(t2, t1) > 0.5 && atomic_load(&webview_state) != STATE_COMPLETE) {
			return enif_make_badarg(env);
		}
		usleep(5000);
	}

	webview_t w = atomic_load(&webview_ref);

	webview_error_t *ret;
	RefParam *param = enif_alloc(sizeof(RefParam));
	param->w = w;
	run_function((void* (*)(void*))destroy, param, (void**)&ret);	
	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	enif_free(param);
	atomic_store(&webview_ref, NULL);
	atomic_store(&webview_state, STATE_INITIAL);

	return term;
}

static ERL_NIF_TERM set_title_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_ACTIVE) {
		return enif_make_badarg(env);
	}

	webview_t w = atomic_load(&webview_ref);
	webview_error_t *ret;
	char * buffer = read_string(env, argv[0]);
	if (buffer == NULL) return enif_make_badarg(env);

	SetTitleParams *params = enif_alloc(sizeof(SetTitleParams));
	params->w = w;
	params->title = buffer;

	run_function((void* (*)(void*))set_title, params, (void**)&ret);

	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	enif_free((void *)params->title);
	enif_free(params);
	return term;
}

static ERL_NIF_TERM set_size_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_ACTIVE) {
		return enif_make_badarg(env);
	}
	webview_t w = atomic_load(&webview_ref);
	webview_error_t *ret;
	int width;
	int height;
	unsigned int flags;

	if(!enif_get_int(env, argv[0], &width)) return enif_make_badarg(env);
	if(!enif_get_int(env, argv[1], &height)) return enif_make_badarg(env);
	if(!enif_get_uint(env, argv[2], &flags)) return enif_make_badarg(env);

	SetSizeParams params = {w, width, height, flags};
	run_function((void* (*)(void*))set_size, &params, (void**)&ret);

	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	return term;
}

static ERL_NIF_TERM set_html_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_ACTIVE) {
		return enif_make_badarg(env);
	}
	webview_t w = atomic_load(&webview_ref);
	webview_error_t *ret;
	char * buffer = read_string(env, argv[0]);
	if (buffer == NULL) return enif_make_badarg(env);
	SetHTMLParams *params = enif_alloc(sizeof(SetHTMLParams));
	params->w = w;
	params->string = buffer;

	run_function((void* (*)(void*))set_html, params, (void**)&ret);

	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	enif_free((void *)params->string);
	enif_free(params);
	return term;
}

static ERL_NIF_TERM navigate_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_ACTIVE) {
		return enif_make_badarg(env);
	}
	webview_t w = atomic_load(&webview_ref);
	webview_error_t *ret;
	char * buffer = read_string(env, argv[0]);
	if (buffer == NULL) return enif_make_badarg(env);

	NavigateParams *params = enif_alloc(sizeof(NavigateParams));
	params->w = w;
	params->url = buffer;

	run_function((void* (*)(void*))navigate, params, (void**)&ret);

	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	enif_free((void *)params->url);
	enif_free(params);
	return term;
}

static ERL_NIF_TERM init_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_ACTIVE) {
		return enif_make_badarg(env);
	}
	webview_t w = atomic_load(&webview_ref);
	webview_error_t *ret;
	char * buffer = read_string(env, argv[0]);
	if (buffer == NULL) return enif_make_badarg(env);

	InitEvalParams *params = enif_alloc(sizeof(InitEvalParams));
	params->w = w;
	params->code = buffer;
	run_function((void* (*)(void*))init, params, (void**)&ret);

	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	enif_free((void *)params->code);
	enif_free(params);
	return term;
}

static ERL_NIF_TERM eval_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_ACTIVE) {
		return enif_make_badarg(env);
	}
	webview_t w = atomic_load(&webview_ref);
	webview_error_t *ret;
	const char * buffer = read_string(env, argv[0]);
	if (buffer == NULL) return enif_make_badarg(env);

	InitEvalParams *params = enif_alloc(sizeof(InitEvalParams));
	params->w = w;
	params->code = buffer;

	run_function((void* (*)(void*))eval, params, (void**)&ret);

	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	enif_free((void *)params->code);
	enif_free(params);
	return term;
}

static ERL_NIF_TERM terminate_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_RUNNING) {
		return enif_make_atom(env, "nil");
	}
	webview_t w = atomic_load(&webview_ref);
	RefParam *param = enif_alloc(sizeof(RefParam));
	param->w = w;
	webview_error_t *ret = terminate(param);

	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	enif_free(param);
	return term;
}


void dispatch_unbind(webview_t w, char *buf) {
	webview_unbind(w, buf);
	enif_free(buf);
}

void dispatch_set_title(webview_t w, char *buf) {
	webview_set_title(w, buf);
	enif_free(buf);
}

void dispatch_navigate(webview_t w, char *buf) {
	webview_navigate(w, buf);
	enif_free(buf);
}

void dispatch_set_html(webview_t w, char *buf) {
	webview_set_html(w, buf);
	enif_free(buf);
}

void dispatch_init(webview_t w, char *buf) {
	webview_init(w, buf);
	enif_free(buf);
}

void dispatch_eval(webview_t w, char *buf) {
	webview_eval(w, buf);
	enif_free(buf);
}

void dispatch_term(webview_t w, char *n) {
	webview_terminate(w);
}

typedef enum {
	DISPATCH_UNBIND = 0,
	DISPATCH_SET_TITLE = 1,
	DISPATCH_NAVIGATE = 2,
	DISPATCH_SET_HTML = 3,
	DISPATCH_INIT = 4,
	DISPATCH_EVAL = 5,
	DISPATCH_TERM = 6
} dispatch_function_type;

static ERL_NIF_TERM dispatch_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_RUNNING) {
		return enif_make_atom(env, "nil");
	}
	webview_t w = atomic_load(&webview_ref);
	dispatch_function_type t;
	void * f = NULL;
	void * arg = NULL;

	enif_get_int(env, argv[0], (int*)&t);

	switch (t) {
		case DISPATCH_UNBIND:
			f = dispatch_unbind;
			break;
		case DISPATCH_SET_TITLE:
			f = dispatch_set_title;
			break;
		case DISPATCH_NAVIGATE:
			f = dispatch_navigate;
			break;
		case DISPATCH_SET_HTML:
			f = dispatch_set_html;
			break;
		case DISPATCH_INIT:
			f = dispatch_init;
			break;
		case DISPATCH_EVAL:
			f = dispatch_eval;
			break;
		case DISPATCH_TERM:
			f = dispatch_term;
			break;
		default:
			f = NULL;
			break;
	}

	if (f == NULL) {
		return enif_make_badarg(env);
	}

	arg = read_string(env, argv[1]);
	if (arg == NULL) {
		return enif_make_badarg(env);
	}
	webview_error_t ret_val = webview_dispatch(w, f, arg);

	ERL_NIF_TERM term = enif_make_int(env, ret_val);
	return term;
}

static ERL_NIF_TERM get_window_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) == STATE_INITIAL) {
		return enif_make_badarg(env);
	}
	webview_t w = atomic_load(&webview_ref);
	RefParam *param = enif_alloc(sizeof(RefParam));
	param->w = w;
	void * res;
	run_function((void* (*)(void*))get_window, param, &res);
	if (res == NULL) {
		return enif_make_atom(env, "nil");
	}

	void ** handle_res = enif_alloc_resource(HANDLE_RES_TYPE, sizeof(void *));
	*handle_res = res;
	ERL_NIF_TERM term = enif_make_resource(env, handle_res);
	enif_release_resource(handle_res);
	enif_free(param);
	return term;
}

static ERL_NIF_TERM get_native_handle_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) == STATE_INITIAL) {
		return enif_make_badarg(env);
	}
	webview_t w = atomic_load(&webview_ref);
	unsigned int flag;
	enif_get_uint(env, argv[0], &flag);
	void * res;

	GetNativeHandleParams *params = enif_alloc(sizeof(GetNativeHandleParams));

	params->w = w;
	params->flag = flag;

	run_function((void* (*)(void*))get_native_handle, params, (void**)&res);
	if (res == NULL) {
		return enif_make_atom(env, "nil");
	}
	void ** handle_res = enif_alloc_resource(HANDLE_RES_TYPE, sizeof(void *));
	*handle_res = res;
	ERL_NIF_TERM term = enif_make_resource(env, handle_res);
	enif_release_resource(handle_res);
	return term;
}

static ERL_NIF_TERM _bind_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_ACTIVE) {
		return enif_make_badarg(env);
	}
	webview_t w = atomic_load(&webview_ref);
	webview_error_t *ret;

	char * buffer = read_string(env, argv[0]);
	if (buffer == NULL) return enif_make_badarg(env);

	ErlNifPid pid;
	enif_get_local_pid(env, argv[1], &pid);

	BindParams *params = enif_alloc(sizeof(BindParams));

	params->w = w;
	params->name = buffer;
	params->fun = custom_ex_binding;

	BindArg * bindarg = enif_alloc(sizeof(BindArg));
	if (bindarg == NULL) return enif_make_badarg(env);
	bindarg->pid = pid;
	params->arg = bindarg;

	run_function((void* (*)(void*))bind, params, (void **)&ret);

	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	enif_free(params);
	return term;
}

static ERL_NIF_TERM unbind_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_ACTIVE) {
		return enif_make_badarg(env);
	}
	webview_t w = atomic_load(&webview_ref);
	webview_error_t *ret;
	char * buffer = read_string(env, argv[0]);
	if (buffer == NULL) return enif_make_badarg(env);

	UnbindParams *params = enif_alloc(sizeof(UnbindParams));
	params->w = w;
	params->name = buffer;

	run_function((void* (*)(void*))unbind, params, (void **)&ret);

	ERL_NIF_TERM term = enif_make_int(env, *ret);
	enif_free(ret);
	enif_free(params);

	return term;
}

static ERL_NIF_TERM return_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	if (atomic_load(&webview_state) != STATE_RUNNING) {
		return enif_make_badarg(env);
	}
	webview_t w = atomic_load(&webview_ref);
	char * id_buffer = read_string(env, argv[0]);
	int status;
	char * result_buffer;

	if (id_buffer == NULL) return enif_make_badarg(env);
	enif_get_int(env, argv[1], &status);

	result_buffer = read_string(env, argv[2]);
	if (result_buffer == NULL) {
		enif_free(id_buffer);
		return enif_make_badarg(env);
	}
	ReturnParams *params = enif_alloc(sizeof(ReturnParams));
	params->w = w;
	params->id = id_buffer;
	params->status = status;
	params->result = result_buffer;

	return_webview(params);

	return enif_make_int(env, 0);
}

static ERL_NIF_TERM version_webview_nif(ErlNifEnv* env, int argc, const ERL_NIF_TERM argv[]) {
	const webview_version_info_t * vers = webview_version();

	const char * map_str_keys[] = {
		"version_number", "pre_release", "build_metadata"
	}; 

	const char * map_str_vals[] = {
		vers->version_number, vers->pre_release, vers->build_metadata
	};

	const char * vers_map_keys[] = {
		"major", "minor", "patch"
	};

	const int vers_map_vals[] = {
		vers->version.major, vers->version.minor, vers->version.patch
	};

	ERL_NIF_TERM version_map = enif_make_new_map(env);
	for (int i = 0; i < sizeof(vers_map_keys) / sizeof(char*); i++) {
		ERL_NIF_TERM key = enif_make_atom(env, vers_map_keys[i]);
		ERL_NIF_TERM val = enif_make_int(env, vers_map_vals[i]);
		enif_make_map_put(env, version_map, key, val, &version_map);
	}
	ERL_NIF_TERM version_key = enif_make_atom(env, "version");
	ERL_NIF_TERM term = enif_make_new_map(env);
	enif_make_map_put(env, term, version_key, version_map, &term);

	for (int i = 0; i < sizeof(map_str_keys) / sizeof(char*); i++) {
		ERL_NIF_TERM key = enif_make_atom(env, map_str_keys[i]);
		ERL_NIF_TERM val = enif_make_string(env, map_str_vals[i], ERL_NIF_UTF8);
		enif_make_map_put(env, term, key, val, &term);
	}

	return term;
}

static ErlNifFunc nif_funcs[] = {
	{"_create", 2, create_webview_nif},
	{"run", 0, run_webview_nif, ERL_NIF_DIRTY_JOB_CPU_BOUND},
	{"destroy", 0, destroy_webview_nif},
	{"_terminate", 0, terminate_webview_nif},
	{"set_title", 1, set_title_webview_nif},
	{"set_size", 3, set_size_webview_nif},
	{"set_html", 1, set_html_webview_nif},
	{"navigate", 1, navigate_webview_nif},
	{"init", 1, init_webview_nif},
	{"_dispatch", 2, dispatch_webview_nif},
	{"get_window", 0, get_window_webview_nif},
	{"get_native_handle", 1, get_native_handle_webview_nif},
	{"eval", 1, eval_webview_nif},
	{"_bind", 2, _bind_webview_nif},
	{"unbind", 1, unbind_webview_nif},
	{"return", 3, return_webview_nif},
	{"version", 0, version_webview_nif}
};

ERL_NIF_INIT(Elixir.WebView, nif_funcs, load, NULL, NULL, NULL)

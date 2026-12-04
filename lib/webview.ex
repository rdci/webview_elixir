#
# Copyright (c) 2026, webview_elixir contributors
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
# 
# 	http://www.apache.org/licenses/LICENSE-2.0
# 	
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

defmodule WebView do
  @moduledoc """
  WebView is the main module for interacting with a single WebView instance.

  To create a minimal webview:

      WebView.create()
      WebView.set_title(~c"App Window")
      WebView.set_size(800, 600, WebView.Hint.none)
      WebView.set_html(~c"<p>Example Webview</p>")
      WebView.run()
      WebView.destroy()

  """
  @on_load :load_module

  @doc """
  Creates a webview. Calling this function with default arguments creates
  and initializes a new webview instance.

  ## Parameters

    - enable_debugging: Set to true to enable debugging tools (optional).
    - handle: Reference to native window handle (optional).

  ## Returns
    - Reference to the webview instance or nil

  Calling this function more than once without calling `WebView.destroy/0` first raises an error.
  The webview backend must support debugging tools for the enable_debugging option to have any effect.
  """
  def create(enable_debugging \\ 0, handle \\ nil) do
    ref = _create(enable_debugging, handle)
    set_html(~c"")
    ref
  end

  @doc """
  Runs the webview instance. A webview instance must be created first with
  `WebView.create/0`. To destroy the webview instance use `WebView.destroy/0`.
  """
  def run(), do: nif_exception()

  @doc """
  Destroys the webview instance. A webview instance must be created and run before
  it can be destroyed.

  Before calling this function call `WebView.create/0` and `WebView.run/0` first.
  """
  def destroy(), do: nif_exception()

  @doc """
  Set the title of the webview instance's window. 

  ## Parameters

    - title: Charlist containing the text of the title
  """
  def set_title(_title), do: nif_exception()

  @doc """
  Set the size of the webview instance's window.

  ## Parameters

    - width: Integer specifying the window width
    - height: Integer specifying the window height
    - hint: Enumerated type that configures additional window options.

  Can use the WebView.Hint module for possible values or pass the number directly:
  ```text
  WebView.Hint.none  (0) -> Don't set any options for the window
  WebView.Hint.min   (1) -> Set the minimum window size to width x height
  WebView.Hint.max   (2) -> Set the max window size to width x height
  WebView.Hint.fixed (3) -> Set the window to be non-resizable
  ```

  Note that not all of these parameters will have an effect on every platform.
  """

  def set_size(_width, _height, _hint), do: nif_exception()

  @doc """
  Set the html content of the webview instance.

  ## Parameters

    - string: Charlist containing the html text
  """
  def set_html(_string), do: nif_exception()

  @doc """
  Navigates the webview to a URL.

  ## Parameters

    - url: Charlist containing a URL or a data: uri
  """
  def navigate(_url), do: nif_exception()

  @doc """
  Initializes the webview with Javascript code to run prior to page load.

  ## Parameters

    - code: Charlist containing the javascript code
  """
  def init(_code), do: nif_exception()

  @doc """
  Dispatch function to run on the main loop thread.

  ## Parameters
    - f: Atom webview function to call (i.e. :set_html)
    - arg: optional argument
  """
  def dispatch(f, arg \\ ~c"") do
    id =
      case f do
        :unbind -> 0
        :set_title -> 1
        :navigate -> 2
        :set_html -> 3
        :init -> 4
        :eval -> 5
        :terminate -> 6
        _ -> raise ArgumentError
      end

    _dispatch(id, arg)
  end

  @doc """
  Terminates the main loop of the webview instance.
  """
  def terminate() do
    {_, system} = :os.type()

    case system do
      :nt -> dispatch(:terminate)
      _ -> _terminate()
    end
  end

  @doc """
  Gets a reference to the native window.
  """
  def get_window(), do: nif_exception()

  @doc """
  Gets a native handle reference to the webview window, browser, or browser controller. This
  handle can be passed into another NIF if such a library is created that takes a native
  handle as a parameter. Currently, this function is not used.

  ## Parameters
    - type: `WebView.NativeHandle.window_ui`, `WebView.NativeHandle.browser_ui`, `WebView.NativeHandle.browser_controller`
  """
  def get_native_handle(_type), do: nif_exception()

  @doc """
  Evaluates Javascript code in the webview instance.

  ## Parameters
    - code: Charlist containing the Javascript code to run
  """
  def eval(_code), do: nif_exception()

  @doc """
  Creates a new Javascript function binding in the webview instance.

  ## Parameters
    - name: Charlist of the name of the Javascript function to register
    - func: anonymous Elixir function with a single argument designated args
    - return_call: If set to true, return function call result to JS
    - id_args: If set to true, pass {id, args} to the elixir function, where id
    is the call id of the Javascript call.
    
  When the Javscript function is called from the webview, the Elixir function
  func is passed the Javascript function args as a single list of Elixir terms.
  The function arguments from Javascript are decoded as a JSON string.

  For example:

  someFunctionInJS(123, "test") => elixirFunction([123, "test"])

  If return_call is true, return {:ok, result} from the elixir function if the 
  call succeeds, otherwise return :err to indicate to the Javscript caller
  that the call was unsuccessful.
  """
  def bind(name, func, return_call \\ false, id_args \\ false) do
    {:ok, pid} = Task.start(fn -> receive_call(func, return_call, id_args) end)

    if Process.alive?(pid) == false do
      raise "Error: bind: task is not started."
    else
      _bind(name, pid)
    end
  end

  @doc """
  Unbinds a previously created function binding from the webview instance.

  ## Parameters
    - name: Charlist containing the javascript function name
  """
  def unbind(_name), do: nif_exception()

  @doc """
  Returns function call result to Javascript caller.

  ## Parameters
    - id: Charlist of the call id that was passed to the elixir function
    - status: Integer indicating if call was successful. Set to 0 if the
    call was a success or any other number otherwise.
    - result: Charlist containing the result of the elixir function call
  """
  def return(_id, _status, _result), do: nif_exception()

  @doc """
  Returns a map with the version of the webview library and other metadata.
  """
  def version(), do: nif_exception()

  defp nif_exception, do: :erlang.nif_error("Error loading NIF library")

  # don't call these functions starting with underscore directly
  defp _create(_, _), do: nif_exception()
  defp _bind(_, _), do: nif_exception()
  defp _dispatch(_, _), do: nif_exception()
  defp _terminate(), do: nif_exception()

  defp decode_json(s) do
    to_string(s) |> JSON.decode!()
  end

  defp receive_call(func, ret_result, id_args) do
    receive do
      {:call, arg} ->
        {id, args} = arg

        result =
          case id_args do
            true -> func.({id, decode_json(args)})
            _ -> func.(decode_json(args))
          end

        if ret_result == true do
          case result do
            {:ok, res} -> return(id, 0, to_charlist(JSON.encode!(res)))
            :err -> return(id, -1, to_charlist(JSON.encode!(:err)))
          end
        end

        receive_call(func, ret_result, id_args)

      {:quit} ->
        Process.exit(self(), :normal)
    end
  end

  use Task, shutdown: 1000

  @doc """
  This function can be used to start the WebView as part of a supervision tree.

  The keyword options :title, :width, :height, :hint, :html, :init, :eval can
  be set to configure the WebView parameters. If the :exit_on_close option is
  set to true, then shut down the application when the window is closed (default).

  For example:

      children = [
        {WebView, title: ~c"Application"}
      ]
      
      Supervisor.start_link(children, strategy: :one_for_all)

  The :bind option can be used to configure function bindings. If the value is
  set to a {name, func} tuple, then the function and name are passed to bind.
  It also accepts a list of {name, func} tuples to register multiple functions.

  Example:

      Supervisor.start_link([
        {WebView,
          bind: [
            {~c"f", fn _ -> IO.puts ~c'F called' end},
            {~c"quit", fn _ -> WebView.terminate() end}
          ],
          html: ~c"
            <button onclick='f()'>Click</button>
            <button onclick='quit()'>Quit</button>
          ",
          exit_on_close: false}
        ],
      strategy: :one_for_all)

  """
  def start_link(options) do
    Task.start_link(fn ->
      WebView.create()
      if title = Keyword.get(options, :title), do: WebView.set_title(title)

      if width = Keyword.get(options, :width) do
        if height = Keyword.get(options, :height) do
          hint = Keyword.get(options, :hint, 0)
          WebView.set_size(width, height, hint)
        end
      end

      if html = Keyword.get(options, :html), do: WebView.set_html(html)
      if init_js = Keyword.get(options, :init), do: WebView.init(init_js)
      if eval_js = Keyword.get(options, :eval), do: WebView.eval(eval_js)

      if bind_f = Keyword.get(options, :bind) do
        cond do
          is_list(bind_f) -> Enum.each(bind_f, fn {name, fun} -> WebView.bind(name, fun) end)
          is_tuple({name, fun} = bind_f) -> WebView.bind(name, fun)
        end
      end

      Task.start_link(fn ->
        Process.flag(:trap_exit, true)

        receive do
          {:EXIT, _from, _reason} ->
            WebView.terminate()
            WebView.destroy()
        end
      end)

      WebView.run()
      if Keyword.get(options, :exit_on_close, true), do: System.stop(0)
    end)
  end

  defp load_module do
    dir = Path.join([:code.priv_dir(:webview_elixir), "webview_nif"])
    {_, system} = :os.type()

    dir =
      case system do
        :nt -> String.replace(dir, "/", "\\")
        _ -> dir
      end

    dir = to_charlist(dir)
    :erlang.load_nif(dir, 0)
  end
end

defmodule WebView.NativeHandle do
  @moduledoc """
  WebView.NativeHandle is a module for the different native handle types:

      WebView.NativeHandle.window_ui
      WebView.NativeHandle.widget_ui
      WebView.NativeHandle.browser_controller
  """
  @types [
    window_ui: 0,
    widget_ui: 1,
    browser_controller: 2
  ]

  for {name, value} <- @types do
    def unquote(name)(), do: unquote(value)
  end
end

defmodule WebView.Hint do
  @moduledoc """
  WebView.Hint is a module that represents window size hints. These can be used when
  setting the size of the window to indicate additional options to pass to the window
  manager. See `WebView.set_size/3` for more information.
  """
  @types [
    none: 0,
    min: 1,
    max: 2,
    fixed: 3
  ]

  for {name, value} <- @types do
    def unquote(name)(), do: unquote(value)
  end
end

defmodule WebView.Errors do
  @moduledoc """
  WebView.Error is a module for return codes of library functions that don't return
  a reference. The library function return value can be matched to test for errors.

  For example:

      if WebView.bind(~c'f', & &1) == WebView.Errors.duplicate do
        IO.inspect ("Error: javascript function already registered.")
      end
  """
  @types [
    missing_dep: -5,
    canceled: -4,
    state_invalid: -3,
    arg_invalid: -2,
    unspecified: -1,
    ok: 0,
    duplicate: 1,
    not_found: 2
  ]

  for {name, value} <- @types do
    def unquote(name)(), do: unquote(value)
  end
end

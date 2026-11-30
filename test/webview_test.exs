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

defmodule WebViewTest do
  use ExUnit.Case

  test "start a webview" do
    WebView.create()
    auto_close_window()

    WebView.set_title(~c"Test")
    WebView.set_size(800, 600, WebView.Hint.none())
    WebView.set_html(~c"<h1>Welcome to the WebView</h1>")
    WebView.run()
    WebView.destroy()
  end

  # test "navigate to a url" do
  # w = WebView.create
  # WebView.set_title(~c"Navigate Test")
  # WebView.set_size(800, 600, 0)
  # WebView.navigate(~c"http://localhost:8000/")
  # WebView.run w
  # WebView.destroy w
  # end

  test "webview eval" do
    WebView.create()
    auto_close_window()

    WebView.set_title(~c"Test")
    WebView.init(~c"setTimeout(() => { window.document.body.style.background='gray'; }, 10);")
    WebView.eval(~c"window.document.write('Testing eval');")
    WebView.run()
    WebView.destroy()
  end

  test "webview version" do
    assert Map.fetch!(WebView.version(), :version_number)
           |> to_string
           |> Version.parse!() ==
             %Version{major: 0, minor: 12, patch: 0}
  end

  test "bind function call" do
    WebView.create()
    auto_close_window(1000)

    {:ok, agent1} = Agent.start(fn -> 0 end)
    {:ok, agent2} = Agent.start(fn -> [] end)

    WebView.bind(~c"func1", fn _ -> Agent.update(agent1, fn x -> x + 1 end) end)
    WebView.bind(~c"func2", fn args -> Agent.update(agent2, fn l -> [hd(args) | l] end) end)

    WebView.set_title(~c"Test")
    WebView.set_html(~c"Testing bind function")

    WebView.init(
      ~c"window.onload = () => { var i = 0; for(i = 0; i < 10000; i++) { func1(); func2(i); }; }"
    )

    WebView.run()
    WebView.destroy()

    assert Agent.get(agent1, fn x -> x end) == 10000
    assert Agent.get(agent2, fn l -> l end) |> Enum.reverse() == Range.to_list(0..9999)
  end

  test "unbind function" do
    {:ok, agent} = Agent.start(fn -> 0 end)
    WebView.create()
    auto_close_window()

    WebView.bind(~c"f1", fn _ -> Agent.update(agent, fn x -> x + 1 end) end)
    WebView.bind(~c"f2", fn _ -> Agent.update(agent, fn x -> x + 2 end) end)
    WebView.set_title(~c"Test")
    WebView.set_html(~c"<p>Testing function unbinding</p>")
    WebView.init(~c"setTimeout(() => { f1(); f2(); }, 300)")
    WebView.unbind(~c"f1")
    WebView.unbind(~c"f2")

    WebView.run()
    WebView.destroy()

    assert Agent.get(agent, fn x -> x end) == 0
  end

  test "dispatch" do
    WebView.create()
    auto_close_window()

    WebView.set_title(~c"Test")
    WebView.set_html(~c"Temporary text")

    Task.start(fn ->
      WebView.dispatch(:set_html, ~c"<p>Setting HTML</p>")
      WebView.dispatch(:set_title, ~c"New Title")

      WebView.dispatch(
        :init,
        ~c"setTimeout(() => { window.document.body.style.background='#aaa'; }, 10);"
      )

      WebView.dispatch(:eval, ~c"window.document.write('Test Complete')")
      # WebView.dispatch(:navigate, ~c"http://localhost:8000/")
    end)

    WebView.run()
    WebView.destroy()
  end

  test "terminate window" do
    WebView.create()

    WebView.set_html(~c"Testing terminating window...window should auto-close in a moment.")

    Task.start(fn ->
      Process.sleep(500)
      WebView.terminate()
    end)

    WebView.run()
    WebView.destroy()
  end

  defp assert_ok(c) do
    assert c == WebView.Errors.ok()
  end

  test "start link" do
    Process.sleep(500)

    children = [
      {WebView, title: ~c"Application"}
    ]

    {:ok, pid} = Supervisor.start_link(children, strategy: :one_for_all)
    _ref = Process.monitor(pid)
    Supervisor.stop(pid)

    receive do
      _msg ->
        Process.sleep(200)
    end
  end

  test "return types" do
    WebView.create()
    auto_close_window()

    assert_ok(WebView.set_title(~c"Test Window"))
    assert_ok(WebView.set_size(400, 400, 0))
    assert_ok(WebView.bind(~c"func", fn _ -> :ok end))
    assert WebView.bind(~c"func", fn _ -> :ok end) == WebView.Errors.duplicate()
    assert WebView.bind(~c"func", fn _ -> :ok end) == WebView.Errors.duplicate()
    assert_ok(WebView.init(~c"setTimeout(() => { let i = 1 + 1; }, 100);"))
    assert_ok(WebView.eval(~c"window.document.write('test');"))
    assert_ok(WebView.set_html(~c"<p>Return types test</p>"))
    assert_ok(WebView.navigate(~c"data:text/html,%3Ch1%3ETestURI%3C%2Fh1%3E"))

    assert is_reference(WebView.get_window())

    assert is_reference(WebView.get_native_handle(WebView.NativeHandle.window_ui())) ||
             WebView.get_native_handle(WebView.NativeHandle.window_ui()) == nil

    assert is_reference(WebView.get_native_handle(WebView.NativeHandle.widget_ui())) ||
             WebView.get_native_handle(WebView.NativeHandle.widget_ui()) == nil

    assert is_reference(WebView.get_native_handle(WebView.NativeHandle.browser_controller())) ||
             WebView.get_native_handle(WebView.NativeHandle.browser_controller()) == nil

    assert_ok(WebView.run())
    assert_ok(WebView.destroy())
  end

  test "function result" do
    {:ok, agent} = Agent.start(fn -> [] end)

    WebView.create()

    WebView.bind(~c"f", fn _ -> {:ok, "result"} end, true)
    WebView.bind(~c"ret", fn arg -> Agent.update(agent, fn _ -> arg end) end)
    WebView.bind(~c"quit", fn _ -> WebView.terminate() end)

    WebView.init(
      ~c"window.onload = () => { f().then((res) => { ret('Result: ' + res); quit(); }) }"
    )

    WebView.set_html(~c"")
    WebView.run()
    WebView.destroy()

    Process.sleep(300)

    assert Agent.get(agent, & &1) == ["Result: result"]
  end

  test "window size hints" do
    WebView.Hint.__info__(:functions)
    |> Enum.reverse()
    |> Enum.each(fn {fun, _} ->
      hint = apply(WebView.Hint, fun, [])
      WebView.create()

      Task.start(fn ->
        Process.sleep(300)
        WebView.terminate()
      end)

      assert_ok(WebView.set_title(to_charlist("Test Window #{hint}")))
      assert_ok(WebView.set_size(400, 400, hint))
      WebView.run()
      WebView.destroy()
    end)
  end

  test "native window handle" do
    WebView.create()
    auto_close_window()

    assert is_reference(WebView.get_window())
    WebView.run()
    WebView.destroy()
  end

  test "native handle" do
    WebView.create()
    auto_close_window()

    assert WebView.get_native_handle(0) != nil
    WebView.run()

    WebView.destroy()
  end

  defp auto_close_window(delay \\ 500) do
    Task.start(fn ->
      Process.sleep(delay)
      WebView.terminate()
    end)
  end
end

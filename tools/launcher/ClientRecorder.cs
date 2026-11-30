// A small launcher only for the original client with the recorder. No server. It opens the game in
// normal or debug mode (debugit), takes the memory snapshot on a button, saves the recording when the game
// closes, and shows what the recordings still miss.
//
// Build: tools\launcher\build_client.bat  ->  build\launcher\subvulpes-client-recorder.exe
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;

class ClientRecorder : Form
{
    string root, dir, python = "python";
    Process game;
    bool debugRun;
    string saveDir;
    Button playNormal, playDebug, dump, refresh;
    Label status;
    ListBox tasks, funcs;
    // One task: the text of what to do, and the lines of the functions that need it.
    readonly List<string> taskText = new List<string>();
    readonly List<List<string>> taskFuncs = new List<List<string>>();
    readonly Timer clock = new Timer { Interval = 20000 };

    static readonly string[] RecordFiles = { "sv_args.txt", "sv_snapshot.bin", "sv_packets.bin", "subvulpes.log" };

    [STAThread]
    static void Main(string[] args)
    {
        Application.EnableVisualStyles();
        Application.Run(new ClientRecorder(args.Length > 0 ? args[0] : null));
    }

    ClientRecorder(string folder)
    {
        Text = "SubVulpes client recorder";
        ClientSize = new Size(940, 560);
        MinimumSize = new Size(700, 400);
        root = FindRoot();
        dir = folder ?? Path.Combine(root, @"build\client_test");

        playNormal = new Button { Text = "Play (normal)", Width = 130, Height = 32 };
        playDebug = new Button { Text = "Play (debug)", Width = 130, Height = 32 };
        dump = new Button { Text = "Dump now", Width = 110, Height = 32, Enabled = false };
        refresh = new Button { Text = "Refresh list", Width = 110, Height = 32 };
        status = new Label { AutoSize = false, Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleLeft, Text = "Ready." };
        var top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 44, Padding = new Padding(8, 6, 8, 0) };
        top.Controls.AddRange(new Control[] { playNormal, playDebug, dump, refresh });
        var bottom = new Panel { Dock = DockStyle.Bottom, Height = 30, Padding = new Padding(10, 0, 10, 0) };
        bottom.Controls.Add(status);
        tasks = new ListBox { Dock = DockStyle.Fill, IntegralHeight = false, Font = new Font("Consolas", 10) };
        funcs = new ListBox { Dock = DockStyle.Fill, IntegralHeight = false, Font = new Font("Consolas", 9), HorizontalScrollbar = true };
        var split = new SplitContainer { Dock = DockStyle.Fill, SplitterDistance = 430 };
        split.Panel1.Controls.Add(tasks);
        split.Panel2.Controls.Add(funcs);
        Controls.Add(split);
        Controls.Add(top);
        Controls.Add(bottom);

        playNormal.Click += delegate { Play(false); };
        playDebug.Click += delegate { Play(true); };
        dump.Click += delegate { Dump(); };
        refresh.Click += delegate { Refresh(false); };
        tasks.SelectedIndexChanged += delegate { ShowFunctions(); };
        clock.Tick += delegate { if (game != null) Refresh(true); };
        Shown += delegate { Refresh(false); };
        FormClosing += delegate(object s, FormClosingEventArgs e) {
            if (game != null && !game.HasExited &&
                MessageBox.Show("The game is open. Close the launcher anyway? The recording is saved only when the game closes.",
                                Text, MessageBoxButtons.YesNo) != DialogResult.Yes)
                e.Cancel = true;
        };
    }

    string FindRoot()
    {
        string d = AppDomain.CurrentDomain.BaseDirectory;
        for (int i = 0; i < 6 && d != null; i++) {
            if (File.Exists(Path.Combine(d, @"instrumentation\recording\coverage.py"))) return d;
            d = Path.GetDirectoryName(d.TrimEnd('\\'));
        }
        return Directory.GetCurrentDirectory();
    }

    void Say(string text) { status.Text = text; }

    // ------------------------------------------------------------ the game

    void Play(bool debug)
    {
        string exe = Path.Combine(dir, "subrosa_fixed.exe");
        string proxy = Path.Combine(root, @"build\hook\client\wsock32.dll");
        if (!File.Exists(exe)) { Say("No subrosa_fixed.exe in " + dir); return; }
        if (!File.Exists(proxy)) { Say("No recording proxy: build it with tools\\build_hook.bat"); return; }
        try {
            string stamp = DateTime.Now.ToString("yyyyMMdd-HHmmss");
            string before = Path.Combine(dir, "recordings_before", stamp);
            foreach (string name in RecordFiles) {
                string path = Path.Combine(dir, name);
                if (!File.Exists(path)) continue;
                Directory.CreateDirectory(before);
                File.Move(path, Path.Combine(before, name));
            }
            File.Delete(Path.Combine(dir, "snapshot_now.txt"));
            File.Copy(proxy, Path.Combine(dir, "wsock32.dll"), true);
            // snapshot_after=0: no timer. The snapshot comes from the Dump button.
            string ini = "[hooks]\r\nhooks=1\r\nlifted=1\r\noriginal_only=1\r\nverify=0\r\nrecord_args=1\r\nrecord_imports=1\r\n" +
                         "snapshot_after=0\r\nrecord_total_mb=100\r\n";
            if (debug) ini += "\r\n[client]\r\ndebugit=1\r\n";
            File.WriteAllText(Path.Combine(dir, "subvulpes.ini"), ini, Encoding.ASCII);
            Run("instrumentation\\recording\\coverage.py --side client --focus \"" + dir + "\"");
            debugRun = debug;
            saveDir = Path.Combine(root, @"build\recordings\client-play-" + stamp + (debug ? "-debug" : ""));
            game = new Process {
                StartInfo = new ProcessStartInfo(exe) { WorkingDirectory = dir, UseShellExecute = false },
                EnableRaisingEvents = true
            };
            game.Exited += delegate { if (!IsDisposed) BeginInvoke(new Action(GameClosed)); };
            game.Start();
            playNormal.Enabled = playDebug.Enabled = false;
            dump.Enabled = true;
            clock.Start();
            Say("The game runs" + (debug ? " in debug mode" : "") + ". Set up each situation, then press Dump now.");
        } catch (Exception ex) {
            if (game != null) { game.Dispose(); game = null; }
            Say("Cannot start the game: " + ex.Message);
        }
    }

    // The recorder looks for this file once each second, writes sv_snapshot.bin and deletes the file.
    void Dump()
    {
        try {
            File.WriteAllText(Path.Combine(dir, "snapshot_now.txt"), "", Encoding.ASCII);
            Say("Snapshot asked. The game can freeze for a few seconds while the file is written.");
        } catch (Exception ex) {
            Say("Cannot ask for the snapshot: " + ex.Message);
        }
    }

    void GameClosed()
    {
        if (game == null) return;
        int code = game.ExitCode;
        game.Dispose();
        game = null;
        clock.Stop();
        playNormal.Enabled = playDebug.Enabled = true;
        dump.Enabled = false;
        try {
            Directory.CreateDirectory(saveDir);
            foreach (string name in new List<string>(RecordFiles) { "subvulpes.ini" }) {
                string path = Path.Combine(dir, name);
                if (File.Exists(path)) File.Move(path, Path.Combine(saveDir, name));
            }
            Say("The game closed (code 0x" + code.ToString("X8") + "). Saved in " + saveDir);
        } catch (Exception ex) {
            Say("Cannot save the recording: " + ex.Message);
        }
        Refresh(false);
    }

    // ------------------------------------------------------------ what is missing

    void Run(string arguments)
    {
        var info = new ProcessStartInfo(python, "-I " + arguments) {
            WorkingDirectory = root, UseShellExecute = false, CreateNoWindow = true,
            RedirectStandardOutput = true, RedirectStandardError = true
        };
        using (var p = Process.Start(info)) {
            p.StandardOutput.ReadToEnd();
            p.StandardError.ReadToEnd();
            p.WaitForExit();
        }
    }

    void Refresh(bool live)
    {
        try {
            Run("instrumentation\\recording\\coverage.py --side client" + (live ? " --live \"" + dir + "\"" : ""));
            Parse(Path.Combine(root, @"build\recordings\CHECKLIST-client.md"));
        } catch (Exception ex) {
            Say("Cannot read the list: " + ex.Message + " (Python must be on the PATH.)");
        }
    }

    // The checklist: "### area: what to do" and then "- [ ] name (n of 2 calls). hint". One task is one
    // text of what to do, with the functions that wait for it.
    void Parse(string path)
    {
        if (!File.Exists(path)) return;
        int keep = tasks.SelectedIndex;
        var byText = new Dictionary<string, List<string>>();
        var order = new List<string>();
        string current = null;
        bool missing = false;
        foreach (string line in File.ReadAllLines(path)) {
            if (line.StartsWith("## ")) { missing = line.Trim() == "## Missing"; continue; }
            if (!missing) continue;
            Match head = Regex.Match(line, @"^### [^:]*: (.*)$");
            if (head.Success) { current = head.Groups[1].Value; continue; }
            if (current != null && line.StartsWith("- [ ] ")) {
                if (!byText.ContainsKey(current)) { byText[current] = new List<string>(); order.Add(current); }
                byText[current].Add(line.Substring(6));
            }
        }
        order.Sort((a, b) => byText[b].Count.CompareTo(byText[a].Count));
        taskText.Clear();
        taskFuncs.Clear();
        tasks.BeginUpdate();
        tasks.Items.Clear();
        int total = 0;
        foreach (string text in order) {
            taskText.Add(text);
            taskFuncs.Add(byText[text]);
            total += byText[text].Count;
            tasks.Items.Add(byText[text].Count.ToString().PadLeft(4) + "  " + text);
        }
        tasks.EndUpdate();
        if (keep >= 0 && keep < tasks.Items.Count) tasks.SelectedIndex = keep;
        if (game == null) Say(total + " functions still miss recorded calls, in " + order.Count + " tasks.");
    }

    void ShowFunctions()
    {
        funcs.Items.Clear();
        int i = tasks.SelectedIndex;
        if (i < 0 || i >= taskFuncs.Count) return;
        foreach (string line in taskFuncs[i]) funcs.Items.Add(line);
    }
}

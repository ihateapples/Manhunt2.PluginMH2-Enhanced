using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;
using Microsoft.Win32;

namespace PluginMH2Installer
{
    internal static class Program
    {
        [STAThread]
        private static int Main(string[] args)
        {
            int result = InstallerForm.RunCommandLine(args);

            if (result >= 0)
                return result;

            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new InstallerForm());
            return 0;
        }
    }

    internal sealed class InstallerForm : Form
    {
        private const string PluginResource = "Payload.PluginMH2.asi";
        private const string LoaderResource = "Payload.dinput8.dll";
        private const string DebugMenuResource = "Payload.Manhunt2.DebugMenu.asi";
        private const string DebugMenuIniResource = "Payload.Manhunt2.DebugMenu.ini";

        private readonly TextBox _txtPath = new TextBox();
        private readonly Label _lblStatus = new Label();
        private readonly TextBox _txtLog = new TextBox();

        private readonly CheckBox _chk60Fps = new CheckBox();
        private readonly CheckBox _chkCleanHeadshots = new CheckBox();
        private readonly CheckBox _chkFirearms = new CheckBox();
        private readonly CheckBox _chkDecals = new CheckBox();
        private readonly CheckBox _chkLegal = new CheckBox();
        private readonly CheckBox _chkRats = new CheckBox();
        private readonly CheckBox _chkShake = new CheckBox();
        private readonly CheckBox _chkCameraPitch = new CheckBox();
        private readonly CheckBox _chkExecDecals = new CheckBox();
        private readonly CheckBox _chkExecCam = new CheckBox();
        private readonly CheckBox _chkFirstPerson = new CheckBox();
        private readonly CheckBox _chkLog = new CheckBox();
        private readonly CheckBox _chkDebugMenu = new CheckBox();
        private readonly CheckBox _chkWindowed = new CheckBox();

        private readonly NumericUpDown _nudFov = new NumericUpDown();
        private readonly NumericUpDown _nudStreaming = new NumericUpDown();
        private readonly NumericUpDown _nudKey = new NumericUpDown();

        private readonly Button _btnInstall = new Button();
        private readonly Button _btnUninstall = new Button();
        private readonly Button _btnOpen = new Button();

        private bool _silent;
        private string _silentLogPath;

        internal static int RunCommandLine(string[] args)
        {
            if (args == null || args.Length == 0)
                return -1;

            string command = args[0].TrimStart('-', '/').ToLowerInvariant();

            if (command == "install" || command == "uninstall")
            {
                if (args.Length < 2)
                {
                    MessageBox.Show(
                        "Usage:\n\n" +
                        "  PluginMH2-Setup.exe --install \"C:\\path\\to\\Manhunt 2\"\n" +
                        "  PluginMH2-Setup.exe --uninstall \"C:\\path\\to\\Manhunt 2\"\n\n" +
                        "Run the installer without arguments to use the graphical interface.",
                        "PluginMH2 Setup", MessageBoxButtons.OK, MessageBoxIcon.Information);
                    return 2;
                }

                string dir = args[1].Trim().Trim('"');

                using (InstallerForm form = new InstallerForm())
                {
                    form._silent = true;
                    form._silentLogPath = Path.Combine(Path.GetTempPath(), "PluginMH2-Setup.log");

                    try
                    {
                        form._txtPath.Text = dir;
                        bool ok = command == "install" ? form.Install() : form.Uninstall();

                        if (!ok && form._txtLog.TextLength > 0)
                        {
                            try
                            {
                                File.AppendAllText(form._silentLogPath,
                                    Environment.NewLine + "Command: " + command + " \"" + dir + "\"" + Environment.NewLine);
                            }
                            catch
                            {
                            }
                        }

                        return ok ? 0 : 1;
                    }
                    catch (Exception ex)
                    {
                        try
                        {
                            File.AppendAllText(form._silentLogPath,
                                "ERROR: " + ex + Environment.NewLine);
                        }
                        catch
                        {
                        }

                        return 1;
                    }
                }
            }

            if (command == "help" || command == "?")
            {
                MessageBox.Show(
                    "PluginMH2 Setup\n\n" +
                    "Graphical install:\n" +
                    "  Run PluginMH2-Setup.exe and pick your Manhunt 2 folder.\n\n" +
                    "Command line install:\n" +
                    "  PluginMH2-Setup.exe --install \"C:\\path\\to\\Manhunt 2\"\n\n" +
                    "Command line uninstall:\n" +
                    "  PluginMH2-Setup.exe --uninstall \"C:\\path\\to\\Manhunt 2\"\n\n" +
                    "The command line mode writes a log to %TEMP%\\PluginMH2-Setup.log.",
                    "PluginMH2 Setup", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return 0;
            }

            // Unknown arguments: fall back to the graphical interface.
            return -1;
        }

        public InstallerForm()
        {
            Text = "PluginMH2 Installer";
            ClientSize = new Size(704, 716);
            MinimumSize = new Size(720, 754);
            StartPosition = FormStartPosition.CenterScreen;
            Font = new Font("Segoe UI", 9F, FontStyle.Regular, GraphicsUnit.Point);
            BackColor = Color.FromArgb(245, 246, 248);

            BuildUi();
            DetectGame();
        }

        private void BuildUi()
        {
            Label lblTitle = new Label();
            lblTitle.Text = "PluginMH2 Setup";
            lblTitle.Font = new Font("Segoe UI Semibold", 16F, FontStyle.Bold);
            lblTitle.AutoSize = true;
            lblTitle.Location = new Point(12, 10);
            Controls.Add(lblTitle);

            Label lblSubtitle = new Label();
            lblSubtitle.Text = "Firearms executions, 60 FPS, first person mode, decal fixes and more for Manhunt 2.";
            lblSubtitle.AutoSize = true;
            lblSubtitle.ForeColor = Color.FromArgb(90, 96, 104);
            lblSubtitle.Location = new Point(15, 45);
            Controls.Add(lblSubtitle);

            Label lblFolder = new Label();
            lblFolder.Text = "Manhunt 2 folder:";
            lblFolder.AutoSize = true;
            lblFolder.Location = new Point(15, 82);
            Controls.Add(lblFolder);

            _txtPath.Location = new Point(15, 104);
            _txtPath.Size = new Size(556, 25);
            _txtPath.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            _txtPath.TextChanged += delegate { UpdateStatus(); };
            Controls.Add(_txtPath);

            Button btnBrowse = new Button();
            btnBrowse.Text = "Browse...";
            btnBrowse.Location = new Point(581, 102);
            btnBrowse.Size = new Size(108, 29);
            btnBrowse.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            btnBrowse.Click += delegate { BrowseForFolder(); };
            Controls.Add(btnBrowse);

            _lblStatus.Location = new Point(15, 134);
            _lblStatus.Size = new Size(674, 20);
            _lblStatus.AutoEllipsis = true;
            _lblStatus.ForeColor = Color.FromArgb(90, 96, 104);
            Controls.Add(_lblStatus);

            GroupBox grp = new GroupBox();
            grp.Text = "Features";
            grp.Location = new Point(15, 160);
            grp.Size = new Size(674, 382);
            grp.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            Controls.Add(grp);

            int col1 = 14;
            int col2 = 344;
            int row = 24;
            int step = 27;

            AddFeature(grp, _chk60Fps, "60 FPS patch (removes the 30 FPS cap)", col1, row + step * 0);
            AddFeature(grp, _chkCleanHeadshots, "Clean headshots (Manhunt 1 behaviour)", col1, row + step * 1);
            AddFeature(grp, _chkFirearms, "Unlock all firearm execution levels", col1, row + step * 2);
            AddFeature(grp, _chkDecals, "Fix disappearing decals", col1, row + step * 3);
            AddFeature(grp, _chkLegal, "Skip legal / startup screens", col1, row + step * 4);
            AddFeature(grp, _chkRats, "Restore rats / cockroaches", col1, row + step * 5);

            AddFeature(grp, _chkShake, "Disable camera shake", col2, row + step * 0);
            AddFeature(grp, _chkCameraPitch, "Camera pitch / Y-axis fix (mh2Patch)", col2, row + step * 1);
            AddFeature(grp, _chkExecDecals, "Fix execution blood decals (mh2Patch)", col2, row + step * 2);
            AddFeature(grp, _chkExecCam, "Disable execution camera", col2, row + step * 3);
            AddFeature(grp, _chkFirstPerson, "First person mode", col2, row + step * 4);
            AddFeature(grp, _chkLog, "Write PluginMH2.log", col2, row + step * 5);
            AddFeature(grp, _chkDebugMenu, "Manhunt 2 Debug Menu (press F1 in game)", col1, row + step * 6);
            AddFeature(grp, _chkWindowed, "Windowed mode (normal resizable window)", col2, row + step * 6);

            _chkDecals.Checked = true;
            _chkLegal.Checked = true;
            _chkCameraPitch.Checked = true;
            _chkExecDecals.Checked = true;
            _chkLog.Checked = true;
            _chkDebugMenu.Checked = true;

            _chkFirstPerson.CheckedChanged += delegate { UpdateStatus(); };

            Label lblFov = new Label();
            lblFov.Text = "Field of view (0 = game default):";
            lblFov.AutoSize = true;
            lblFov.Location = new Point(16, 224);
            grp.Controls.Add(lblFov);

            _nudFov.DecimalPlaces = 2;
            _nudFov.Increment = 0.05M;
            _nudFov.Minimum = 0M;
            _nudFov.Maximum = 3M;
            _nudFov.Value = 0M;
            _nudFov.Location = new Point(230, 221);
            _nudFov.Size = new Size(76, 25);
            grp.Controls.Add(_nudFov);

            Label lblStreaming = new Label();
            lblStreaming.Text = "Streaming memory (MB, 0 = default):";
            lblStreaming.AutoSize = true;
            lblStreaming.Location = new Point(16, 260);
            grp.Controls.Add(lblStreaming);

            _nudStreaming.Increment = 16M;
            _nudStreaming.Minimum = 0M;
            _nudStreaming.Maximum = 512M;
            _nudStreaming.Value = 0M;
            _nudStreaming.Location = new Point(230, 257);
            _nudStreaming.Size = new Size(76, 25);
            grp.Controls.Add(_nudStreaming);

            Label lblKey = new Label();
            lblKey.Text = "First person 360 camera key (virtual-key code):";
            lblKey.AutoSize = true;
            lblKey.Location = new Point(16, 296);
            grp.Controls.Add(lblKey);

            _nudKey.Minimum = 1M;
            _nudKey.Maximum = 255M;
            _nudKey.Value = 90M;
            _nudKey.Location = new Point(330, 293);
            _nudKey.Size = new Size(60, 25);
            grp.Controls.Add(_nudKey);

            Label lblKeyHint = new Label();
            lblKeyHint.Text = "90 = Z";
            lblKeyHint.AutoSize = true;
            lblKeyHint.ForeColor = Color.FromArgb(110, 115, 122);
            lblKeyHint.Location = new Point(396, 296);
            grp.Controls.Add(lblKeyHint);

            Label lblNote = new Label();
            lblNote.Text = "The installer copies PluginMH2.asi, writes PluginMH2.ini and adds the\n" +
                           "Ultimate ASI Loader (dinput8.dll) if your game does not have one yet.\n" +
                           "The Debug Menu is optional and is configured with Manhunt2.DebugMenu.ini.";
            lblNote.AutoSize = true;
            lblNote.ForeColor = Color.FromArgb(90, 96, 104);
            lblNote.Location = new Point(16, 334);
            grp.Controls.Add(lblNote);

            Label lblLog = new Label();
            lblLog.Text = "Install log:";
            lblLog.AutoSize = true;
            lblLog.Location = new Point(15, 550);
            Controls.Add(lblLog);

            _txtLog.Location = new Point(15, 572);
            _txtLog.Size = new Size(674, 94);
            _txtLog.Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right;
            _txtLog.Multiline = true;
            _txtLog.ReadOnly = true;
            _txtLog.ScrollBars = ScrollBars.Vertical;
            _txtLog.BackColor = Color.White;
            _txtLog.Font = new Font("Consolas", 8.5F, FontStyle.Regular, GraphicsUnit.Point);
            Controls.Add(_txtLog);

            _btnOpen.Text = "Open folder";
            _btnOpen.Location = new Point(15, 676);
            _btnOpen.Size = new Size(110, 30);
            _btnOpen.Anchor = AnchorStyles.Bottom | AnchorStyles.Left;
            _btnOpen.Click += delegate { OpenGameFolder(); };
            Controls.Add(_btnOpen);

            _btnUninstall.Text = "Uninstall";
            _btnUninstall.Location = new Point(470, 676);
            _btnUninstall.Size = new Size(100, 30);
            _btnUninstall.Anchor = AnchorStyles.Bottom | AnchorStyles.Right;
            _btnUninstall.Click += delegate { Uninstall(); };
            Controls.Add(_btnUninstall);

            _btnInstall.Text = "Install";
            _btnInstall.Location = new Point(576, 676);
            _btnInstall.Size = new Size(113, 30);
            _btnInstall.Anchor = AnchorStyles.Bottom | AnchorStyles.Right;
            _btnInstall.BackColor = Color.FromArgb(43, 108, 191);
            _btnInstall.ForeColor = Color.White;
            _btnInstall.FlatStyle = FlatStyle.Flat;
            _btnInstall.FlatAppearance.BorderColor = Color.FromArgb(32, 86, 156);
            _btnInstall.Click += delegate { Install(); };
            Controls.Add(_btnInstall);
        }

        private static void AddFeature(GroupBox parent, CheckBox box, string text, int x, int y)
        {
            box.Text = text;
            box.AutoSize = true;
            box.Location = new Point(x, y);
            parent.Controls.Add(box);
        }

        private void UpdateStatus()
        {
            string dir = _txtPath.Text.Trim();

            if (dir.Length == 0)
            {
                _lblStatus.Text = "Select the folder that contains Manhunt2.exe.";
                _lblStatus.ForeColor = Color.FromArgb(90, 96, 104);
                return;
            }

            if (LooksLikeGame(dir))
            {
                _lblStatus.Text = "Ready to install into: " + dir;
                _lblStatus.ForeColor = Color.FromArgb(28, 120, 54);
            }
            else
            {
                _lblStatus.Text = "Manhunt2.exe was not found in that folder.";
                _lblStatus.ForeColor = Color.FromArgb(178, 46, 46);
            }
        }

        private void BrowseForFolder()
        {
            using (FolderBrowserDialog dialog = new FolderBrowserDialog())
            {
                dialog.Description = "Select your Manhunt 2 installation folder";
                dialog.ShowNewFolderButton = false;

                if (Directory.Exists(_txtPath.Text.Trim()))
                    dialog.SelectedPath = _txtPath.Text.Trim();

                if (dialog.ShowDialog(this) == DialogResult.OK)
                {
                    string selected = NormalizeGameFolder(dialog.SelectedPath);
                    _txtPath.Text = selected;
                }
            }
        }

        private void OpenGameFolder()
        {
            string dir = _txtPath.Text.Trim();

            if (!Directory.Exists(dir))
            {
                MessageBox.Show(this, "The folder does not exist.", "PluginMH2", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }

            try
            {
                Process.Start("explorer.exe", "\"" + dir + "\"");
            }
            catch (Exception ex)
            {
                Log("Could not open folder: " + ex.Message);
            }
        }

        private bool Install()
        {
            string dir = NormalizeGameFolder(_txtPath.Text.Trim());

            if (!LooksLikeGame(dir))
            {
                Notify(
                    "Please select the folder that contains Manhunt2.exe.\n\n" +
                    "Example: C:\\Program Files (x86)\\Steam\\steamapps\\common\\Manhunt 2",
                    "PluginMH2", MessageBoxIcon.Warning);
                return false;
            }

            _txtPath.Text = dir;
            _btnInstall.Enabled = false;
            _btnUninstall.Enabled = false;
            Cursor = Cursors.WaitCursor;

            try
            {
                Log("");
                Log("=== Install started ===");
                Log("Target: " + dir);

                BackupIfExists(dir, "PluginMH2.asi");
                BackupIfExists(dir, "PluginMH2.ini");
                BackupIfExists(dir, "PluginMH2.log");
                BackupIfExists(dir, "PluginMH2-README.txt");

                using (Stream stream = OpenPayload(PluginResource, "PluginMH2.asi", Path.Combine("payload", "PluginMH2.asi")))
                {
                    if (stream == null)
                        throw new FileNotFoundException(
                            "PluginMH2.asi is missing from this installer.\n" +
                            "Place PluginMH2.asi next to the installer or rebuild it with build.ps1.");

                    WriteStreamToFile(stream, Path.Combine(dir, "PluginMH2.asi"));
                }

                Log("Installed PluginMH2.asi");

                File.WriteAllText(Path.Combine(dir, "PluginMH2.ini"), BuildIni(), Encoding.ASCII);
                Log("Wrote PluginMH2.ini");

                File.WriteAllText(Path.Combine(dir, "PluginMH2-README.txt"), BuildReadme(), Encoding.ASCII);
                Log("Wrote PluginMH2-README.txt");

                if (_chkDebugMenu.Checked)
                    InstallDebugMenu(dir);

                EnsureAsiLoader(dir);

                Log("=== Install complete ===");
                Notify(
                    "PluginMH2 was installed successfully.\n\n" +
                    "Start Manhunt 2. If you enabled first person mode, press Z in game\n" +
                    "(or the key you configured) to use the free camera.\n\n" +
                    (_chkDebugMenu.Checked ? "Press F1 in game to open the Debug Menu.\n" : ""),
                    "PluginMH2", MessageBoxIcon.Information);

                return true;
            }
            catch (Exception ex)
            {
                Log("ERROR: " + ex.Message);
                Notify("Installation failed:\n\n" + ex.Message, "PluginMH2", MessageBoxIcon.Error);
                return false;
            }
            finally
            {
                Cursor = Cursors.Default;
                _btnInstall.Enabled = true;
                _btnUninstall.Enabled = true;
            }
        }

        private bool Uninstall()
        {
            string dir = NormalizeGameFolder(_txtPath.Text.Trim());

            if (!Directory.Exists(dir))
            {
                Notify("Please select your Manhunt 2 folder first.", "PluginMH2", MessageBoxIcon.Warning);
                return false;
            }

            bool confirmed = Confirm(
                "Remove PluginMH2.asi, PluginMH2.ini, PluginMH2.log, the readme and the Debug Menu?\n\n" +
                "The ASI loader (dinput8.dll) is left in place so other mods keep working.",
                "Uninstall PluginMH2");

            if (!confirmed)
                return false;

            string[] files =
            {
                "PluginMH2.asi",
                "PluginMH2.ini",
                "PluginMH2.log",
                "PluginMH2-README.txt",
                "Manhunt2.DebugMenu.asi",
                "Manhunt2.DebugMenu.ini"
            };

            Log("");
            Log("=== Uninstall started ===");

            foreach (string name in files)
            {
                string path = Path.Combine(dir, name);
                try
                {
                    if (File.Exists(path))
                    {
                        File.Delete(path);
                        Log("Removed " + name);
                    }
                }
                catch (Exception ex)
                {
                    Log("Could not remove " + name + ": " + ex.Message);
                }
            }

            Log("=== Uninstall complete ===");
            Notify("PluginMH2 files were removed.", "PluginMH2", MessageBoxIcon.Information);
            return true;
        }

        private void Notify(string text, string caption, MessageBoxIcon icon)
        {
            if (_silent)
            {
                Log(caption + ": " + text.Replace("\n", " "));
                return;
            }

            MessageBox.Show(this, text, caption, MessageBoxButtons.OK, icon);
        }

        private bool Confirm(string text, string caption)
        {
            if (_silent)
                return true;

            return MessageBox.Show(this, text, caption, MessageBoxButtons.YesNo, MessageBoxIcon.Question) == DialogResult.Yes;
        }

        private void InstallDebugMenu(string dir)
        {
            using (Stream stream = OpenPayload(DebugMenuResource, "Manhunt2.DebugMenu.asi",
                       Path.Combine("payload", "Manhunt2.DebugMenu.asi")))
            {
                if (stream == null)
                {
                    Log("WARNING: Manhunt2.DebugMenu.asi payload is missing from this installer.");
                    Notify(
                        "The Debug Menu was selected, but its payload is missing from this installer.\n\n" +
                        "Download MH2DebugMenu.zip and place Manhunt2.DebugMenu.asi next to this installer,\n" +
                        "or rebuild with build.ps1.",
                        "PluginMH2", MessageBoxIcon.Warning);
                    return;
                }

                BackupIfExists(dir, "Manhunt2.DebugMenu.asi");
                WriteStreamToFile(stream, Path.Combine(dir, "Manhunt2.DebugMenu.asi"));
            }

            Log("Installed Manhunt2.DebugMenu.asi");

            string iniPath = Path.Combine(dir, "Manhunt2.DebugMenu.ini");

            if (File.Exists(iniPath))
            {
                Log("Kept existing Manhunt2.DebugMenu.ini (key bindings preserved)");
                return;
            }

            using (Stream stream = OpenPayload(DebugMenuIniResource, "Manhunt2.DebugMenu.ini",
                       Path.Combine("payload", "Manhunt2.DebugMenu.ini")))
            {
                if (stream == null)
                {
                    Log("WARNING: Manhunt2.DebugMenu.ini payload is missing. The menu will use default keys.");
                    return;
                }

                WriteStreamToFile(stream, iniPath);
            }

            Log("Wrote Manhunt2.DebugMenu.ini");
        }

        private void EnsureAsiLoader(string dir)
        {
            string[] loaderNames = { "dinput8.dll", "dsound.dll", "d3d8.dll", "winmm.dll", "version.dll", "ddraw.dll" };

            foreach (string name in loaderNames)
            {
                if (File.Exists(Path.Combine(dir, name)))
                {
                    Log("ASI loader already present: " + name);
                    return;
                }
            }

            using (Stream stream = OpenPayload(LoaderResource, "dinput8.dll", Path.Combine("payload", "dinput8.dll")))
            {
                if (stream == null)
                {
                    Log("WARNING: Ultimate ASI Loader payload is missing.");
                    Log("Place dinput8.dll (Ultimate ASI Loader) next to this installer and run it again.");
                    Notify(
                        "PluginMH2.asi was installed, but no ASI loader was found.\n\n" +
                        "Download Ultimate ASI Loader and place dinput8.dll in the game folder,\n" +
                        "or place dinput8.dll next to this installer and run it again.",
                        "PluginMH2", MessageBoxIcon.Warning);
                    return;
                }

                WriteStreamToFile(stream, Path.Combine(dir, "dinput8.dll"));
            }

            Log("Installed Ultimate ASI Loader as dinput8.dll");
        }

        private static Stream OpenPayload(string resourceName, params string[] fallbackRelativePaths)
        {
            Assembly assembly = Assembly.GetExecutingAssembly();
            Stream stream = assembly.GetManifestResourceStream(resourceName);

            if (stream != null)
                return stream;

            foreach (string name in assembly.GetManifestResourceNames())
            {
                if (name.EndsWith(resourceName, StringComparison.OrdinalIgnoreCase))
                    return assembly.GetManifestResourceStream(name);
            }

            string baseDir = AppDomain.CurrentDomain.BaseDirectory;

            foreach (string relative in fallbackRelativePaths)
            {
                string path = Path.Combine(baseDir, relative);
                if (File.Exists(path))
                    return File.OpenRead(path);
            }

            return null;
        }

        private static void WriteStreamToFile(Stream stream, string path)
        {
            using (FileStream output = File.Create(path))
            {
                byte[] buffer = new byte[81920];
                int read;

                while ((read = stream.Read(buffer, 0, buffer.Length)) > 0)
                    output.Write(buffer, 0, read);
            }
        }

        private static void BackupIfExists(string dir, string fileName)
        {
            string path = Path.Combine(dir, fileName);

            if (!File.Exists(path))
                return;

            string backup = path + ".bak-" + DateTime.Now.ToString("yyyyMMdd-HHmmss");
            File.Copy(path, backup, true);
        }

        private string BuildIni()
        {
            StringBuilder ini = new StringBuilder();

            ini.AppendLine("; PluginMH2 configuration (generated by the installer)");
            ini.AppendLine("; https://github.com/ermaccer/Manhunt2.PluginMH2");
            ini.AppendLine(";");
            ini.AppendLine("; Edit this file while Manhunt 2 is closed. true / false are expected.");
            ini.AppendLine();
            ini.AppendLine("[Settings]");
            ini.AppendLine("; Removes the legal / copyright screens shown at startup.");
            ini.AppendLine("bDisableLegalScreen = " + Bool(_chkLegal.Checked));
            ini.AppendLine();
            ini.AppendLine("; Restores the large number of rats/cockroaches seen in console versions.");
            ini.AppendLine("bForceRatsToAppear = " + Bool(_chkRats.Checked));
            ini.AppendLine();
            ini.AppendLine("; Removes the 30 FPS cap. This is a timing patch, test your setup.");
            ini.AppendLine("bEnable60FPSPatch = " + Bool(_chk60Fps.Checked));
            ini.AppendLine();
            ini.AppendLine("; Heads only explode with shotguns / sniper rifles, like the first Manhunt.");
            ini.AppendLine("bEnableCleanHeadshots = " + Bool(_chkCleanHeadshots.Checked));
            ini.AppendLine();
            ini.AppendLine("; Disables the first-person camera shake.");
            ini.AppendLine("bDisableCameraShake = " + Bool(_chkShake.Checked));
            ini.AppendLine();
            ini.AppendLine("; Allows firearms to use all three execution levels.");
            ini.AppendLine("bEnableAllExecutionLevelsForFirearms = " + Bool(_chkFirearms.Checked));
            ini.AppendLine();
            ini.AppendLine("; Fixes normal decals disappearing when they hit geometry.");
            ini.AppendLine("bFixDisappearingDecals = " + Bool(_chkDecals.Checked));
            ini.AppendLine();
            ini.AppendLine("; --- Features ported from MAJEST1C_R3's mh2Patch ---");
            ini.AppendLine("; Replaces the vanilla camera pitch update (proper Y-axis and recoil).");
            ini.AppendLine("bEnableCameraPitchFix = " + Bool(_chkCameraPitch.Checked));
            ini.AppendLine();
            ini.AppendLine("; Restores blood / damage decals during executions.");
            ini.AppendLine("bFixExecutionDecals = " + Bool(_chkExecDecals.Checked));
            ini.AppendLine();
            ini.AppendLine("; Removes the cinematic camera angle during executions.");
            ini.AppendLine("bDisableExecutionCamera = " + Bool(_chkExecCam.Checked));
            ini.AppendLine();
            ini.AppendLine("; --- First person mode ---");
            ini.AppendLine("bFirstPersonMode = " + Bool(_chkFirstPerson.Checked));
            ini.AppendLine("bFirstPersonAutoResetCamera = true");
            ini.AppendLine("bDisableCloseupTransparency = " + Bool(_chkFirstPerson.Checked));
            ini.AppendLine();
            ini.AppendLine("; Field of view multiplier. 0.0 keeps the game default. Try 1.1 - 1.3.");
            ini.AppendLine("fFOVFactor = " + _nudFov.Value.ToString("0.0##", CultureInfo.InvariantCulture));
            ini.AppendLine();
            ini.AppendLine("; Streaming memory in MB (0 = game default, max 512).");
            ini.AppendLine("iStreamingMemory = " + ((int)_nudStreaming.Value).ToString(CultureInfo.InvariantCulture));
            ini.AppendLine();
            ini.AppendLine("; Virtual-key code for the first person 360 camera. 90 = Z.");
            ini.AppendLine("iFirstPersonCameraUnlockKey = " + ((int)_nudKey.Value).ToString(CultureInfo.InvariantCulture));
            ini.AppendLine();
            ini.AppendLine("; --- Window ---");
            ini.AppendLine("; Normal resizable desktop window instead of exclusive fullscreen.");
            ini.AppendLine("bWindowedMode = " + Bool(_chkWindowed.Checked));
            ini.AppendLine();
            ini.AppendLine("; Window client size. 0 = use the resolution selected in the game.");
            ini.AppendLine("iWindowWidth = 0");
            ini.AppendLine("iWindowHeight = 0");
            ini.AppendLine();
            ini.AppendLine("; Write PluginMH2.log next to the plugin.");
            ini.AppendLine("bEnableLog = " + Bool(_chkLog.Checked));
            ini.AppendLine();

            return ini.ToString();
        }

        private static string BuildReadme()
        {
            StringBuilder text = new StringBuilder();

            text.AppendLine("PluginMH2");
            text.AppendLine("=========");
            text.AppendLine();
            text.AppendLine("Firearms execution restoration, 60 FPS patch, first person mode and more.");
            text.AppendLine();
            text.AppendLine("The plugin is configured in PluginMH2.ini next to PluginMH2.asi.");
            text.AppendLine("Close Manhunt 2 before editing it.");
            text.AppendLine();
            text.AppendLine("First person mode");
            text.AppendLine("-----------------");
            text.AppendLine("Set bFirstPersonMode = true, then press the 360 camera key in game (Z by default).");
            text.AppendLine("Hold the key to look around freely. Aiming enables the 360 camera automatically.");
            text.AppendLine();
            text.AppendLine("Debug Menu (optional)");
            text.AppendLine("---------------------");
            text.AppendLine("Press F1 in game to open or close the menu.");
            text.AppendLine("Use UP/DOWN to pick an entry, ENTER to open or execute and BACKSPACE to go back.");
            text.AppendLine("Keys can be changed in Manhunt2.DebugMenu.ini.");
            text.AppendLine();
            text.AppendLine("Credits");
            text.AppendLine("-------");
            text.AppendLine("ermaccer, sor3nt and MAJEST1C_R3.");
            text.AppendLine("Camera pitch and execution decal fixes are based on MAJEST1C_R3's mh2Patch.");
            text.AppendLine("Debug Menu by ermaccer.");
            text.AppendLine("Bundled ASI loader: Ultimate ASI Loader by ThirteenAG.");
            text.AppendLine();

            return text.ToString();
        }

        private static string Bool(bool value)
        {
            return value ? "true" : "false";
        }

        private void Log(string message)
        {
            string line = DateTime.Now.ToString("HH:mm:ss") + "  " + message;

            if (_txtLog.TextLength > 0)
                _txtLog.AppendText(Environment.NewLine);

            _txtLog.AppendText(line);
            _txtLog.SelectionStart = _txtLog.TextLength;
            _txtLog.ScrollToCaret();

            if (_silentLogPath != null)
            {
                try
                {
                    File.AppendAllText(_silentLogPath, line + Environment.NewLine);
                }
                catch
                {
                }
            }
        }

        private void DetectGame()
        {
            string found = FindGameFolder();

            if (found != null)
            {
                _txtPath.Text = found;
                Log("Detected Manhunt 2 at: " + found);
            }
            else
            {
                Log("Manhunt 2 was not detected automatically. Use Browse... to locate it.");
            }

            UpdateStatus();
        }

        private static string NormalizeGameFolder(string dir)
        {
            if (string.IsNullOrWhiteSpace(dir))
                return dir;

            dir = dir.Trim().TrimEnd('\\', '/');

            if (LooksLikeGame(dir))
                return dir;

            string nested = Path.Combine(dir, "Manhunt 2");
            if (LooksLikeGame(nested))
                return nested;

            return dir;
        }

        private static bool LooksLikeGame(string dir)
        {
            try
            {
                if (!Directory.Exists(dir))
                    return false;

                foreach (string exe in Directory.GetFiles(dir, "*.exe"))
                {
                    string name = Path.GetFileName(exe);

                    if (string.Equals(name, "Manhunt2.exe", StringComparison.OrdinalIgnoreCase) ||
                        string.Equals(name, "Manhunt 2.exe", StringComparison.OrdinalIgnoreCase))
                    {
                        return true;
                    }
                }
            }
            catch
            {
                return false;
            }

            return false;
        }

        private static string FindGameFolder()
        {
            List<string> candidates = new List<string>();

            AddSteamCandidates(candidates);
            AddRegistryCandidates(candidates);

            candidates.Add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),
                "Downloads", "Manhunt2-SteamRIP.com", "Manhunt 2"));

            string[] driveRoots = { @"C:\Games\Manhunt 2", @"C:\Manhunt 2", @"D:\Games\Manhunt 2", @"D:\Manhunt 2" };
            candidates.AddRange(driveRoots);

            foreach (string candidate in candidates)
            {
                if (LooksLikeGame(candidate))
                    return candidate;
            }

            string downloads = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Downloads");
            string scanned = ScanForGameFolder(downloads, 3);
            if (scanned != null)
                return scanned;

            return null;
        }

        private static void AddSteamCandidates(List<string> candidates)
        {
            List<string> steamRoots = new List<string>();

            string programFilesX86 = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86);
            string programFiles = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles);

            steamRoots.Add(Path.Combine(programFilesX86, "Steam"));
            steamRoots.Add(Path.Combine(programFiles, "Steam"));

            string steamPath = ReadRegistryString(RegistryHive.CurrentUser, RegistryView.Default,
                @"Software\Valve\Steam", "SteamPath");

            if (!string.IsNullOrEmpty(steamPath))
                steamRoots.Add(steamPath);

            string steamInstall = ReadRegistryString(RegistryHive.LocalMachine, RegistryView.Registry32,
                @"SOFTWARE\Valve\Steam", "InstallPath");

            if (!string.IsNullOrEmpty(steamInstall))
                steamRoots.Add(steamInstall);

            foreach (string steamRoot in steamRoots)
            {
                if (string.IsNullOrEmpty(steamRoot))
                    continue;

                candidates.Add(Path.Combine(steamRoot, "steamapps", "common", "Manhunt 2"));

                string libraryFile = Path.Combine(steamRoot, "steamapps", "libraryfolders.vdf");

                try
                {
                    if (!File.Exists(libraryFile))
                        continue;

                    string text = File.ReadAllText(libraryFile);
                    MatchCollection matches = Regex.Matches(text, "\"path\"\\s*\"([^\"]+)\"");

                    foreach (Match match in matches)
                    {
                        string library = match.Groups[1].Value.Replace("\\\\", "\\");
                        candidates.Add(Path.Combine(library, "steamapps", "common", "Manhunt 2"));
                    }
                }
                catch
                {
                    // Registry / VDF parsing is best effort only.
                }
            }
        }

        private static void AddRegistryCandidates(List<string> candidates)
        {
            string[] uninstallPaths =
            {
                @"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall",
                @"SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall"
            };

            foreach (string uninstallPath in uninstallPaths)
            {
                try
                {
                    using (RegistryKey root = RegistryKey.OpenBaseKey(RegistryHive.LocalMachine, RegistryView.Registry32))
                    using (RegistryKey uninstall = root.OpenSubKey(uninstallPath))
                    {
                        if (uninstall == null)
                            continue;

                        foreach (string subKeyName in uninstall.GetSubKeyNames())
                        {
                            using (RegistryKey subKey = uninstall.OpenSubKey(subKeyName))
                            {
                                if (subKey == null)
                                    continue;

                                string displayName = subKey.GetValue("DisplayName") as string;

                                if (string.IsNullOrEmpty(displayName) ||
                                    displayName.IndexOf("Manhunt 2", StringComparison.OrdinalIgnoreCase) < 0)
                                {
                                    continue;
                                }

                                string location = subKey.GetValue("InstallLocation") as string;

                                if (!string.IsNullOrEmpty(location))
                                    candidates.Add(location);

                                string icon = subKey.GetValue("DisplayIcon") as string;

                                if (!string.IsNullOrEmpty(icon))
                                {
                                    string cleaned = icon.Trim('"');
                                    int comma = cleaned.LastIndexOf(',');

                                    if (comma > 0)
                                        cleaned = cleaned.Substring(0, comma);

                                    try
                                    {
                                        string directory = Path.GetDirectoryName(cleaned);

                                        if (!string.IsNullOrEmpty(directory))
                                            candidates.Add(directory);
                                    }
                                    catch
                                    {
                                    }
                                }
                            }
                        }
                    }
                }
                catch
                {
                }
            }
        }

        private static string ScanForGameFolder(string root, int maxDepth)
        {
            try
            {
                if (!Directory.Exists(root))
                    return null;

                Queue<KeyValuePair<string, int>> queue = new Queue<KeyValuePair<string, int>>();
                queue.Enqueue(new KeyValuePair<string, int>(root, 0));

                while (queue.Count > 0)
                {
                    KeyValuePair<string, int> current = queue.Dequeue();

                    if (LooksLikeGame(current.Key))
                        return current.Key;

                    if (current.Value >= maxDepth)
                        continue;

                    try
                    {
                        foreach (string directory in Directory.GetDirectories(current.Key))
                            queue.Enqueue(new KeyValuePair<string, int>(directory, current.Value + 1));
                    }
                    catch
                    {
                    }
                }
            }
            catch
            {
            }

            return null;
        }

        private static string ReadRegistryString(RegistryHive hive, RegistryView view, string path, string valueName)
        {
            try
            {
                using (RegistryKey baseKey = RegistryKey.OpenBaseKey(hive, view))
                using (RegistryKey key = baseKey.OpenSubKey(path))
                {
                    if (key == null)
                        return null;

                    return key.GetValue(valueName) as string;
                }
            }
            catch
            {
                return null;
            }
        }
    }
}

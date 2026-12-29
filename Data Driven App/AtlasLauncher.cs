using System;
using System.IO;
using System.IO.Compression;
using System.Diagnostics;
using System.Drawing;
using System.Reflection;
using System.Windows.Forms;

internal static class AtlasLauncher
{
    [STAThread]
    private static void Main()
    {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);

        string directory = null;

        try
        {
            string key = Environment.GetEnvironmentVariable(
                "REST_COUNTRIES_API_KEY");

            if (String.IsNullOrWhiteSpace(key))
                key = RequestKey();

            if (String.IsNullOrWhiteSpace(key))
                return;

            directory = Path.Combine(
                Path.GetTempPath(),
                "ATLAS_" + Guid.NewGuid().ToString("N"));

            Directory.CreateDirectory(directory);

            string archive = Path.Combine(
                directory, "payload.zip");

            using (Stream input =
                Assembly.GetExecutingAssembly()
                .GetManifestResourceStream("AtlasPayload"))
            {
                if (input == null)
                    throw new Exception(
                        "Embedded application is missing.");

                using (FileStream output =
                    File.Create(archive))
                {
                    input.CopyTo(output);
                }
            }

            ZipFile.ExtractToDirectory(
                archive, directory);

            File.Delete(archive);

            ProcessStartInfo start =
                new ProcessStartInfo();

            start.FileName = Path.Combine(
                directory,
                "CountryFactsExplorer.exe");

            start.WorkingDirectory = directory;
            start.UseShellExecute = false;

            start.EnvironmentVariables[
                "REST_COUNTRIES_API_KEY"] = key.Trim();

            using (Process app = Process.Start(start))
            {
                if (app != null)
                    app.WaitForExit();
            }
        }
        catch (Exception error)
        {
            MessageBox.Show(
                error.Message,
                "ATLAS - Application Error",
                MessageBoxButtons.OK,
                MessageBoxIcon.Error);
        }
        finally
        {
            if (directory != null &&
                Directory.Exists(directory))
            {
                try
                {
                    Directory.Delete(directory, true);
                }
                catch
                {
                    // Temporary files may still be in use.
                }
            }
        }
    }

    private static string RequestKey()
    {
        using (Form form = new Form())
        {
            form.Text = "ATLAS | Secure API Setup";
            form.ClientSize = new Size(500, 260);
            form.StartPosition =
                FormStartPosition.CenterScreen;

            form.FormBorderStyle =
                FormBorderStyle.FixedDialog;

            form.MaximizeBox = false;
            form.MinimizeBox = false;

            form.BackColor =
                Color.FromArgb(15, 25, 43);

            form.ForeColor = Color.White;

            Label title = new Label();
            title.Text = "Welcome to ATLAS.";
            title.Font = new Font(
                "Segoe UI", 22, FontStyle.Bold);

            title.ForeColor =
                Color.FromArgb(45, 212, 191);

            title.SetBounds(25, 20, 450, 48);

            Label description = new Label();

            description.Text =
                "Enter your REST Countries API key " +
                "to explore live country information.";

            description.Font =
                new Font("Segoe UI", 11);

            description.SetBounds(
                28, 80, 445, 48);

            TextBox input = new TextBox();

            input.Font =
                new Font("Segoe UI", 12);

            input.UseSystemPasswordChar = true;
            input.SetBounds(28, 135, 444, 32);

            Button launch = new Button();

            launch.Text = "Launch ATLAS";
            launch.SetBounds(28, 190, 215, 42);

            launch.BackColor =
                Color.FromArgb(13, 148, 136);

            launch.ForeColor = Color.White;
            launch.FlatStyle = FlatStyle.Flat;

            launch.DialogResult = DialogResult.OK;

            Button cancel = new Button();

            cancel.Text = "Cancel";
            cancel.SetBounds(257, 190, 215, 42);

            cancel.BackColor =
                Color.FromArgb(51, 65, 85);

            cancel.ForeColor = Color.White;
            cancel.FlatStyle = FlatStyle.Flat;

            cancel.DialogResult =
                DialogResult.Cancel;

            form.Controls.AddRange(
                new Control[] {
                    title, description,
                    input, launch, cancel
                });

            form.AcceptButton = launch;
            form.CancelButton = cancel;

            return form.ShowDialog() == DialogResult.OK
                ? input.Text.Trim()
                : null;
        }
    }
}

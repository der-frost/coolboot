using System;
using System.ComponentModel;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Media;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace DxwndAlternative
{
    static class Dunkel
    {
        public static readonly bool Kontrast = SystemInformation.HighContrast;
        public static readonly Color Hintergrund = Farbe(0x1E1E1E, SystemColors.Window);
        public static readonly Color Feld = Farbe(0x292929, SystemColors.Control);
        public static readonly Color Knopf = Farbe(0x2F2F2F, SystemColors.Control);
        public static readonly Color Beruehrt = Farbe(0x3F3F3F, SystemColors.Control);
        public static readonly Color Rand = Farbe(0x6E6E6E, SystemColors.ControlDark);
        public static readonly Color Text = Farbe(0xF2F2F2, SystemColors.WindowText);
        public static readonly Color Nebentext = Farbe(0xA8A8A8, SystemColors.GrayText);
        public static readonly Color Grau = Farbe(0x6F6F6F, SystemColors.GrayText);
        public static readonly Color Seite = Farbe(0x252525, SystemColors.Window);
        public static readonly Color Still = Farbe(0x2B2B2B, SystemColors.Control);
        public static readonly Color StillBeruehrt = Farbe(0x363636, SystemColors.Control);
        public static readonly Color Akzent = Farbe(0x9FD8F2, SystemColors.Highlight);
        public static readonly Color AkzentBeruehrt = Farbe(0xB8E4F7, SystemColors.Highlight);
        public static readonly Color AkzentText = Farbe(0x0D2430, SystemColors.HighlightText);
        public static readonly Color Gefahr = Farbe(0xC4483D, SystemColors.Highlight);
        public static readonly Color GefahrText = Farbe(0xFFFFFF, SystemColors.HighlightText);
        public static readonly Color WahlGrund = Farbe(0x1A1A1A, SystemColors.Control);
        public static readonly Color Gewaehlt = Farbe(0x3B3B3B, SystemColors.Highlight);
        public static readonly Color GewaehltText = Farbe(0xFFFFFF, SystemColors.HighlightText);
        public static readonly Color Aus = Farbe(0x4A4A4A, SystemColors.ControlDark);
        public static readonly Color AusKnopf = Farbe(0xD8D8D8, SystemColors.Window);
        public static readonly Color Weg = Kontrast ? SystemColors.Control : Color.FromArgb(140, 70, 70, 70);
        public static readonly Color WegText = Kontrast ? SystemColors.ControlText : Color.FromArgb(204, 255, 255, 255);

        public static readonly int Ecke = Environment.OSVersion.Version >= new Version(10, 0, 22000) ? 6 : 0;

        static Color Farbe(int rgb, Color kontrast)
        {
            return Kontrast ? kontrast : Color.FromArgb(255, Color.FromArgb(rgb));
        }

        [DllImport("dwmapi")] static extern int DwmSetWindowAttribute(IntPtr fenster, int was, ref int wert, int laenge);
        [DllImport("uxtheme", CharSet = CharSet.Unicode)] static extern int SetWindowTheme(IntPtr fenster, string name, string ids);
        [DllImport("uxtheme", EntryPoint = "#135")] static extern int SetPreferredAppMode(int art);

        public static void Anschalten()
        {
            if (Kontrast || Environment.OSVersion.Version < new Version(10, 0, 18362)) return;
            try { SetPreferredAppMode(2); }
            catch (EntryPointNotFoundException) { }
        }

        public static void Titelleiste(IntPtr fenster)
        {
            if (Kontrast) return;
            int an = 1;
            try { if (DwmSetWindowAttribute(fenster, 20, ref an, 4) != 0) DwmSetWindowAttribute(fenster, 19, ref an, 4); }
            catch (DllNotFoundException) { }
        }

        public static void Rollbalken(Control feld)
        {
            if (!Kontrast) feld.HandleCreated += delegate { SetWindowTheme(feld.Handle, "DarkMode_Explorer", null); };
        }

        public static void Faerben(ButtonBase knopf)
        {
            Faerben(knopf, Knopf, Beruehrt, Text);
            knopf.FlatAppearance.BorderColor = Rand;
        }

        public static void Faerben(ButtonBase knopf, Color flaeche, Color beruehrt, Color schrift)
        {
            if (knopf.FlatStyle != FlatStyle.Flat)
            {
                knopf.FlatStyle = FlatStyle.Flat;
                knopf.FlatAppearance.BorderSize = 0;
                knopf.Paint += Abrunden;
            }
            knopf.BackColor = flaeche;
            knopf.ForeColor = schrift;
            knopf.FlatAppearance.MouseOverBackColor = beruehrt;
            knopf.FlatAppearance.MouseDownBackColor = beruehrt;
        }

        public static GraphicsPath Rund(RectangleF flaeche, float ecke)
        {
            var form = new GraphicsPath();
            float d = 2 * ecke;
            if (d <= 0)
            {
                form.AddRectangle(flaeche);
                return form;
            }
            form.AddArc(flaeche.Left, flaeche.Top, d, d, 180, 90);
            form.AddArc(flaeche.Right - d, flaeche.Top, d, d, 270, 90);
            form.AddArc(flaeche.Right - d, flaeche.Bottom - d, d, d, 0, 90);
            form.AddArc(flaeche.Left, flaeche.Bottom - d, d, d, 90, 90);
            form.CloseFigure();
            return form;
        }

        public static void EckenWeg(Graphics g, RectangleF flaeche, float ecke, Color dahinter)
        {
            using (GraphicsPath ecken = Rund(flaeche, ecke))
            using (var farbe = new SolidBrush(dahinter))
            {
                ecken.AddRectangle(flaeche);
                g.FillPath(farbe, ecken);
            }
        }

        public static void Fuellen(Graphics g, RectangleF flaeche, float ecke, Color farbe)
        {
            using (GraphicsPath form = Rund(flaeche, ecke))
            using (var pinsel = new SolidBrush(farbe)) g.FillPath(pinsel, form);
        }

        public static void Umranden(Graphics g, RectangleF flaeche, float ecke, Color farbe, float dicke)
        {
            flaeche.Inflate(-dicke / 2, -dicke / 2);
            using (GraphicsPath form = Rund(flaeche, Math.Max(0, ecke - dicke / 2)))
            using (var stift = new Pen(farbe, dicke)) g.DrawPath(stift, form);
        }

        static void Abrunden(object sender, PaintEventArgs e)
        {
            var knopf = (ButtonBase)sender;
            float dichte = e.Graphics.DpiX / 96f, ecke = Ecke * dichte, dicke = (float)Math.Round(dichte);
            RectangleF flaeche = knopf.ClientRectangle;
            GraphicsState vorher = e.Graphics.Save();
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            e.Graphics.PixelOffsetMode = PixelOffsetMode.Half;
            EckenWeg(e.Graphics, flaeche, ecke, knopf.Parent.BackColor);
            if (!knopf.FlatAppearance.BorderColor.IsEmpty) Umranden(e.Graphics, flaeche, ecke, knopf.FlatAppearance.BorderColor, dicke);
            e.Graphics.Restore(vorher);
        }

        public static ToolTip Tipp()
        {
            var tipp = new ToolTip { OwnerDraw = true, BackColor = Feld, ForeColor = Text };
            tipp.Draw += delegate(object sender, DrawToolTipEventArgs e)
            {
                e.DrawBackground();
                e.DrawBorder();
                e.DrawText();
            };
            return tipp;
        }
    }

    class Druckknopf : Button
    {
        public override void NotifyDefault(bool wert) { }

        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            if (Enabled) return;
            Rectangle innen = Rectangle.Inflate(ClientRectangle, -6, -6);
            using (var grund = new SolidBrush(BackColor)) e.Graphics.FillRectangle(grund, innen);
            TextRenderer.DrawText(e.Graphics, Text, Font, innen, Dunkel.Nebentext, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix | TextFormatFlags.SingleLine);
        }
    }

    class DunklesFenster : Form
    {
        public static bool OhneFokus;

        readonly float dichte;

        public DunklesFenster()
        {
            using (Graphics g = CreateGraphics()) dichte = g.DpiX / 96f;
            Text = Programm.Titel;
            Font = SystemFonts.MessageBoxFont;
            AutoScaleMode = AutoScaleMode.None;
            BackColor = Dunkel.Hintergrund;
            ForeColor = Dunkel.Text;
            ShowIcon = false;
        }

        public int S(int punkte) { return (int)Math.Round(punkte * dichte); }

        public static Font Schrift(float pixel, bool fett = false)
        {
            Font windows = SystemFonts.MessageBoxFont;
            float groesse = windows.Size * pixel / 12;
            return fett && windows.Name == "Segoe UI" ? new Font("Segoe UI Semibold", groesse) : new Font(windows.FontFamily, groesse, fett ? FontStyle.Bold : FontStyle.Regular);
        }

        protected Button Knopf(Control wohin, string text, DialogResult antwort)
        {
            var knopf = new Druckknopf
            {
                Text = text, DialogResult = antwort, AutoSize = true, AutoSizeMode = AutoSizeMode.GrowAndShrink,
                MinimumSize = new Size(S(88), S(32)), Margin = new Padding(S(8), 0, 0, 0)
            };
            Dunkel.Faerben(knopf);
            wohin.Controls.Add(knopf);
            return knopf;
        }

        protected override bool ShowWithoutActivation { get { return OhneFokus; } }

        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            Dunkel.Titelleiste(Handle);
        }
    }

    class Meldungsfenster : DunklesFenster
    {
        Meldungsfenster(string text, string erster, string zweiter, bool zweiterVorn)
        {
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = MinimizeBox = false;
            AutoSize = true;
            AutoSizeMode = AutoSizeMode.GrowAndShrink;
            Padding = new Padding(S(16));

            var tafel = new TableLayoutPanel { AutoSize = true, AutoSizeMode = AutoSizeMode.GrowAndShrink, ColumnCount = 2, Location = new Point(S(16), S(16)) };
            tafel.Controls.Add(new PictureBox { Image = SystemIcons.Warning.ToBitmap(), SizeMode = PictureBoxSizeMode.AutoSize, Margin = new Padding(0, 0, S(14), 0) }, 0, 0);
            tafel.Controls.Add(new Label { Text = text, AutoSize = true, MaximumSize = new Size(S(420), 0), UseMnemonic = false, Margin = new Padding(0, S(6), 0, S(18)) }, 1, 0);

            var knoepfe = new FlowLayoutPanel { AutoSize = true, FlowDirection = FlowDirection.LeftToRight, Anchor = AnchorStyles.Right, Margin = Padding.Empty };
            Button links = Knopf(knoepfe, erster, zweiter == null ? DialogResult.OK : DialogResult.Yes);
            Button rechts = zweiter == null ? links : Knopf(knoepfe, zweiter, DialogResult.No);
            tafel.Controls.Add(knoepfe, 0, 1);
            tafel.SetColumnSpan(knoepfe, 2);
            Controls.Add(tafel);
            AcceptButton = zweiterVorn ? rechts : links;
            ActiveControl = zweiterVorn ? rechts : links;
        }

        protected override bool ProcessDialogKey(Keys taste)
        {
            if (taste != Keys.Escape) return base.ProcessDialogKey(taste);
            DialogResult = DialogResult.Cancel;
            return true;
        }

        public static bool WunschZeigen(IWin32Window besitzer, string text)
        {
            text += Sprache.T("\n\n„Spiel wünschen“ öffnet eine fertige Meldung auf GitHub.", "\n\n\"Request this game\" opens a ready-made report on GitHub.");
            return Zeigen(besitzer, new Meldungsfenster(text, Sprache.T("Spiel wünschen", "Request this game"), "OK", true)) == DialogResult.Yes;
        }

        public static DialogResult Zeigen(IWin32Window besitzer, string text, MessageBoxButtons knoepfe)
        {
            bool frage = knoepfe == MessageBoxButtons.YesNo;
            return Zeigen(besitzer, new Meldungsfenster(text, frage ? Sprache.T("Ja", "Yes") : "OK", frage ? Sprache.T("Nein", "No") : null, false));
        }

        static DialogResult Zeigen(IWin32Window besitzer, Meldungsfenster fenster)
        {
            using (fenster)
            {
                fenster.StartPosition = besitzer == null ? FormStartPosition.CenterScreen : FormStartPosition.CenterParent;
                fenster.ShowInTaskbar = besitzer == null;
                if (!OhneFokus) SystemSounds.Exclamation.Play();
                return fenster.ShowDialog(besitzer);
            }
        }
    }
}

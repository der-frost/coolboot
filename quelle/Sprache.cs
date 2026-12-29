using System.Globalization;

namespace DxwndAlternative
{
    public static class Sprache
    {
        public static bool Deutsch = IstDeutsch(CultureInfo.CurrentUICulture);

        public static bool IstDeutsch(CultureInfo sprache)
        {
            return sprache.TwoLetterISOLanguageName == "de";
        }

        public static string T(string deutsch, string englisch)
        {
            return Deutsch ? deutsch : englisch;
        }
    }
}

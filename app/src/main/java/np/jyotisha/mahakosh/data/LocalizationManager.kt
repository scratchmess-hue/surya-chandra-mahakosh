package np.jyotisha.mahakosh.data

enum class AppLanguage(val code: String, val displayName: String) {
    NEPALI("ne", "नेपाली"),
    NEWARI_DEVA("new", "नेपालभाषा (देवनागरी)"),
    NEWARI_NEWA("new_script", "𑐣𑐾𑐥𑐵𑐮𑐨𑐵𑐲𑐵 (प्रचलित नेवाः)"),
    HINDI("hi", "हिन्दी"),
    MAITHILI("mai", "मैथिली"),
    SANSKRIT("sa", "संस्कृतम्"),
    GERMAN("de", "Deutsch"),
    ENGLISH("en", "English")
}

object LocalizationManager {
    private val DEVANAGARI_DIGITS = charArrayOf('०', '१', '२', '३', '४', '५', '६', '७', '८', '९')

    fun formatNumber(input: String, useNativeDigits: Boolean, lang: AppLanguage): String {
        if (!useNativeDigits || lang == AppLanguage.ENGLISH || lang == AppLanguage.GERMAN) return input
        val sb = StringBuilder(input.length)
        for (ch in input) {
            if (ch in '0'..'9') sb.append(DEVANAGARI_DIGITS[ch - '0']) else sb.append(ch)
        }
        return sb.toString()
    }

    val BS_MONTHS_NE = listOf(
        "वैशाख", "जेठ", "असार", "साउन", "भदौ", "असोज",
        "कार्तिक", "मंसिर", "पुष", "माघ", "फागुन", "चैत"
    )
    val BS_MONTHS_EN = listOf(
        "Baisakh", "Jestha", "Ashadh", "Shrawan", "Bhadra", "Ashwin",
        "Kartik", "Mangsir", "Poush", "Magh", "Falgun", "Chaitra"
    )

    val NS_MONTHS_NE = listOf(
        "कछला", "थिंला", "पोहेला", "सिल्ला", "चिल्ला", "च्वला",
        "बछला", "तछला", "दिल्ला", "गुंला", "यंला", "कौला"
    )
    val NS_MONTHS_NEWA = listOf(
        "𑐎𑐕𑐮𑐵", "𑐠𑐶𑑄𑐮𑐵", "𑐥𑑀𑐴𑐾𑐮𑐵", "𑐳𑐶𑐮𑑂𑐮𑐵", "𑐔𑐶𑐮𑑂𑐮𑐵", "𑐔𑑂𑐰𑐮𑐵",
        "𑐧𑐕𑐮𑐵", "𑐟𑐕𑐮𑐵", "𑐡𑐶𑐮𑑂𑐮𑐵", "𑐐𑐸𑑄𑐮𑐵", "𑐫𑑄𑐮𑐵", "𑐎𑑅𑐮𑐵"
    )
    val NS_MONTHS_EN = listOf(
        "Kachhala", "Thinla", "Pohela", "Silla", "Chilla", "Chwala",
        "Bachhala", "Tachhala", "Dilla", "Gunla", "Yanla", "Kaula"
    )

    val TITHI_NAMES_NE = listOf(
        "प्रतिपदा", "द्वितीया", "तृतीया", "चतुर्थी", "पञ्चमी", "षष्ठी", "सप्तमी", "अष्टमी",
        "नवमी", "दशमी", "एकादशी", "द्वादशी", "त्रयोदशी", "चतुर्दशी", "पूर्णिमा",
        "प्रतिपदा", "द्वितीया", "तृतीया", "चतुर्थी", "पञ्चमी", "षष्ठी", "सप्तमी", "अष्टमी",
        "नवमी", "दशमी", "एकादशी", "द्वादशी", "त्रयोदशी", "चतुर्दशी", "औंसी"
    )
    val TITHI_NAMES_EN = listOf(
        "Pratipada", "Dwitiya", "Tritiya", "Chaturthi", "Panchami", "Shashthi", "Saptami", "Ashtami",
        "Navami", "Dashami", "Ekadashi", "Dwadashi", "Trayodashi", "Chaturdashi", "Purnima",
        "Pratipada", "Dwitiya", "Tritiya", "Chaturthi", "Panchami", "Shashthi", "Saptami", "Ashtami",
        "Navami", "Dashami", "Ekadashi", "Dwadashi", "Trayodashi", "Chaturdashi", "Amavasya"
    )

    val NAKSHATRA_NE = listOf(
        "अश्विनी", "भरणी", "कृत्तिका", "रोहिणी", "मृगशिरा", "आर्द्रा", "पुनर्वसु", "पुष्य", "आश्लेषा",
        "मघा", "पूर्वाफाल्गुनी", "उत्तरफाल्गुनी", "हस्त", "चित्रा", "स्वाती", "विशाखा", "अनुराधा", "ज्येष्ठा",
        "मूल", "पूर्वाषाढा", "उत्तराषाढा", "श्रवण", "धनिष्ठा", "शतभिषा", "पूर्वभाद्रपद", "उत्तरभाद्रपद", "रेवती"
    )
    val NAKSHATRA_EN = listOf(
        "Ashwini", "Bharani", "Krittika", "Rohini", "Mrigashira", "Ardra", "Punarvasu", "Pushya", "Ashlesha",
        "Magha", "Purva Phalguni", "Uttara Phalguni", "Hasta", "Chitra", "Swati", "Vishakha", "Anuradha", "Jyeshtha",
        "Mula", "Purva Ashadha", "Uttara Ashadha", "Shravana", "Dhanishta", "Shatabhisha", "Purva Bhadra", "Uttara Bhadra", "Revati"
    )

    val RASHI_NE = listOf(
        "मेष", "वृष", "मिथुन", "कर्कट", "सिंह", "कन्या",
        "तुला", "वृश्चिक", "धनु", "मकर", "कुम्भ", "मीन"
    )
    val RASHI_EN = listOf(
        "Mesha (Aries)", "Vrishabha (Taurus)", "Mithuna (Gemini)", "Karka (Cancer)",
        "Simha (Leo)", "Kanya (Virgo)", "Tula (Libra)", "Vrishchika (Scorpio)",
        "Dhanu (Sagittarius)", "Makara (Capricorn)", "Kumbha (Aquarius)", "Meena (Pisces)"
    )

    val VAARA_NE = listOf("आइतबार", "सोमबार", "मंगलबार", "बुधबार", "बिहीबार", "शुक्रबार", "शनिबार")
    val VAARA_EN = listOf("Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday")
    val VAARA_DE = listOf("Sonntag (Ravivara)", "Montag (Somavara)", "Dienstag (Mangalavara)", "Mittwoch (Budhavara)", "Donnerstag (Guruvara)", "Freitag (Shukravara)", "Samstag (Shanivara)")

    val PLANET_SHORT_NE = listOf("सू", "च", "मं", "बु", "गु", "शु", "श", "रा", "के", "ल")
    val PLANET_SHORT_EN = listOf("Su", "Mo", "Ma", "Me", "Ju", "Ve", "Sa", "Ra", "Ke", "As")
    val PLANET_NAMES_NE = listOf("सूर्य", "चन्द्र", "मंगल", "बुध", "बृहस्पति", "शुक्र", "शनि", "राहु", "केतु", "लग्न")
    val PLANET_NAMES_EN = listOf("Surya (Sun)", "Chandra (Moon)", "Mangala (Mars)", "Budha (Mercury)", "Guru (Jupiter)", "Shukra (Venus)", "Shani (Saturn)", "Rahu", "Ketu", "Lagna")

    fun navLabels(lang: AppLanguage): List<String> = when (lang) {
        AppLanguage.NEPALI, AppLanguage.HINDI, AppLanguage.MAITHILI, AppLanguage.SANSKRIT ->
            listOf("पात्रो", "कुण्डली", "गणना", "स्क्यान", "वैदिक गणित")
        AppLanguage.NEWARI_DEVA ->
            listOf("पञ्चाङ्ग", "कुण्डली", "ल्याः", "स्क्यान", "वैदिक गणित")
        AppLanguage.NEWARI_NEWA ->
            listOf("𑐥𑐜𑑂𑐔𑐵𑑄𑐐", "𑐎𑐸𑐞𑑂𑐜𑐮𑐷", "𑐮𑑂𑐫𑐵𑑅", "𑐳𑑂𑐎𑑂𑐫𑐵𑐣", "𑐰𑐿𑐡𑐶𑐎 𑐐𑐞𑐶𑐟")
        AppLanguage.GERMAN ->
            listOf("Patro", "Kundali", "Rechner", "Scanner", "Vedik-Mathe")
        AppLanguage.ENGLISH ->
            listOf("Patro", "Kundali", "Calculators", "Scanner", "Vedic Math")
    }
}

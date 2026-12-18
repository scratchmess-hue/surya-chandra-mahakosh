package np.jyotisha.mahakosh.data

enum class AppLanguage(val code: String, val displayName: String) {
    NEPALI("ne", "नेपाली"),
    NEWARI_DEVA("new", "नेपालभाषा"),
    NEWARI_NEWA("new_script", "𑐣𑐾𑐥𑐵𑐮𑐨𑐵𑐲𑐵"),
    HINDI("hi", "हिन्दी"),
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

    val BS_MONTHS_NE = listOf("वैशाख", "जेठ", "असार", "साउन", "भदौ", "असोज", "कार्तिक", "मंसिर", "पुष", "माघ", "फागुन", "चैत")
    val BS_MONTHS_EN = listOf("Baisakh", "Jestha", "Ashadh", "Shrawan", "Bhadra", "Ashwin", "Kartik", "Mangsir", "Poush", "Magh", "Falgun", "Chaitra")

    val NS_MONTHS_NE = listOf("कछला", "थिंला", "पोहेला", "सिल्ला", "चिल्ला", "च्वला", "बछला", "तछला", "दिल्ला", "गुंला", "यंला", "कौला")
    val NS_MONTHS_NEWA = listOf("𑐎𑐕𑐮𑐵", "𑐠𑐶𑑄𑐮𑐵", "𑐥𑑀𑐴𑐾𑐮𑐵", "𑐳𑐶𑐮𑑂𑐮𑐵", "𑐔𑐶𑐮𑑂𑐮𑐵", "𑐔𑑂𑐰𑐮𑐵", "𑐧𑐕𑐮𑐵", "𑐟𑐕𑐮𑐵", "𑐡𑐶𑐮𑑂𑐮𑐵", "𑐐𑐸𑑄𑐮𑐵", "𑐫𑑄𑐮𑐵", "𑐎𑑅𑐮𑐵")
    val NS_MONTHS_EN = listOf("Kachhala", "Thinla", "Pohela", "Silla", "Chilla", "Chwala", "Bachhala", "Tachhala", "Dilla", "Gunla", "Yanla", "Kaula")

    val SHAKA_MONTHS_NE = listOf("चैत्र", "वैशाख", "ज्येष्ठ", "आषाढ", "श्रावण", "भाद्रपद", "आश्विन", "कार्तिक", "मार्गशीर्ष", "पौष", "माघ", "फाल्गुन")
    val SHAKA_MONTHS_EN = listOf("Chaitra", "Vaishakha", "Jyeshtha", "Ashadha", "Shravana", "Bhadrapada", "Ashwin", "Kartika", "Margashirsha", "Pausha", "Magha", "Phalguna")

    val TITHI_NAMES_NE = listOf(
        "शुक्ल प्रतिपदा", "शुक्ल द्वितीया", "शुक्ल तृतीया", "शुक्ल चतुर्थी", "शुक्ल पञ्चमी", "शुक्ल षष्ठी", "शुक्ल सप्तमी", "शुक्ल अष्टमी",
        "शुक्ल नवमी", "शुक्ल दशमी", "शुक्ल एकादशी", "शुक्ल द्वादशी", "शुक्ल त्रयोदशी", "शुक्ल चतुर्दशी", "पूर्णिमा",
        "कृष्ण प्रतिपदा", "कृष्ण द्वितीया", "कृष्ण तृतीया", "कृष्ण चतुर्थी", "कृष्ण पञ्चमी", "कृष्ण षष्ठी", "कृष्ण सप्तमी", "कृष्ण अष्टमी",
        "कृष्ण नवमी", "कृष्ण दशमी", "कृष्ण एकादशी", "कृष्ण द्वादशी", "कृष्ण त्रयोदशी", "कृष्ण चतुर्दशी", "औंसी"
    )
    val TITHI_NAMES_EN = listOf(
        "Shukla Pratipada", "Shukla Dwitiya", "Shukla Tritiya", "Shukla Chaturthi", "Shukla Panchami", "Shukla Shashthi", "Shukla Saptami", "Shukla Ashtami",
        "Shukla Navami", "Shukla Dashami", "Shukla Ekadashi", "Shukla Dwadashi", "Shukla Trayodashi", "Shukla Chaturdashi", "Purnima",
        "Krishna Pratipada", "Krishna Dwitiya", "Krishna Tritiya", "Krishna Chaturthi", "Krishna Panchami", "Krishna Shashthi", "Krishna Saptami", "Krishna Ashtami",
        "Krishna Navami", "Krishna Dashami", "Krishna Ekadashi", "Krishna Dwadashi", "Krishna Trayodashi", "Krishna Chaturdashi", "Amavasya"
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

    val RASHI_NE = listOf("मेष", "वृष", "मिथुन", "कर्कट", "सिंह", "कन्या", "तुला", "वृश्चिक", "धनु", "मकर", "कुम्भ", "मीन")
    val RASHI_EN = listOf("Mesha (Aries)", "Vrishabha (Taurus)", "Mithuna (Gemini)", "Karka (Cancer)", "Simha (Leo)", "Kanya (Virgo)", "Tula (Libra)", "Vrishchika (Scorpio)", "Dhanu (Sagittarius)", "Makara (Capricorn)", "Kumbha (Aquarius)", "Meena (Pisces)")

    val VAARA_NE = listOf("आइतबार", "सोमबार", "मंगलबार", "बुधबार", "बिहीबार", "शुक्रबार", "शनिबार")
    val VAARA_EN = listOf("Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday")
    val VAARA_DE = listOf("Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag")

    val PLANET_SHORT_NE = listOf("सू", "च", "मं", "बु", "गु", "शु", "श", "रा", "के", "ल")
    val PLANET_SHORT_EN = listOf("Su", "Mo", "Ma", "Me", "Ju", "Ve", "Sa", "Ra", "Ke", "As")
    val PLANET_NAMES_NE = listOf("सूर्य", "चन्द्र", "मंगल", "बुध", "बृहस्पति", "शुक्र", "शनि", "राहु", "केतु", "लग्न")
    val PLANET_NAMES_EN = listOf("Surya (Sun)", "Chandra (Moon)", "Mangala (Mars)", "Budha (Mercury)", "Guru (Jupiter)", "Shukra (Venus)", "Shani (Saturn)", "Rahu", "Ketu", "Lagna")

    val FESTIVALS_NE = listOf(
        "नयाँ वर्ष (मेष संक्रान्ति)", "माघे संक्रान्ति", "साउने संक्रान्ति", "घटस्थापना", "विजयादशमी",
        "कोजाग्रत पूर्णिमा", "लक्ष्मी पूजा", "म्हः पूजा / ने.सं. नववर्ष", "भाइटीका", "छठ पर्व", "हरिबोधिनी एकादशी", "हरितालिका तीज",
        "ऋषि पञ्चमी", "जनै पूर्णिमा", "गाईजात्रा", "श्रीकृष्ण जन्माष्टमी", "कुशे औंसी", "नाग पञ्चमी",
        "महाशिवरात्रि", "वसन्त पञ्चमी", "फागु पूर्णिमा (होली)", "राम नवमी", "मातातीर्थ औंसी", "बुद्ध जयन्ती",
        "गुरु पूर्णिमा", "एकादशी व्रत", "पूर्णिमा", "औंसी", "हरिशयनी एकादशी"
    )
    val FESTIVALS_EN = listOf(
        "Bikram Sambat New Year", "Maghe Sankranti", "Shrawan Sankranti", "Ghatasthapana", "Vijaya Dashami",
        "Kojagrat Purnima", "Laxmi Puja", "Mha Puja / NS New Year", "Bhai Tika", "Chhath Parva", "Haribodhini Ekadashi", "Teej",
        "Rishi Panchami", "Janai Purnima", "Gai Jatra", "Krishna Janmashtami", "Kushe Aunsi", "Nag Panchami",
        "Maha Shivaratri", "Basanta Panchami", "Fagu Purnima (Holi)", "Ram Navami", "Mata Tirtha Aunsi", "Buddha Jayanti",
        "Guru Purnima", "Ekadashi Vrata", "Purnima", "Amavasya", "Harishayani Ekadashi"
    )

    val NWARAN_108 = listOf(
        "Chu","Che","Cho","La", "Li","Lu","Le","Lo", "A","I","U","E",
        "O","Va","Vi","Vu", "Ve","Vo","Ka","Ki", "Ku","Gha","Nga","Chha",
        "Ke","Ko","Ha","Hi", "Hu","He","Ho","Da", "Di","Du","De","Do",
        "Ma","Mi","Mu","Me", "Mo","Ta","Ti","Tu", "Te","To","Pa","Pi",
        "Pu","Sha","Na","Tha", "Pe","Po","Ra","Ri", "Ru","Re","Ro","Ta",
        "Ti","Tu","Te","To", "Na","Ni","Nu","Ne", "No","Ya","Yi","Yu",
        "Ye","Yo","Bha","Bhi", "Bhu","Dha","Pha","Dha", "Bhe","Bho","Ja","Ji",
        "Ju","Je","Jo","Kha", "Ga","Gi","Gu","Ge", "Go","Sa","Si","Su",
        "Se","So","Da","Di", "Du","Tha","Jha","Nya", "De","Do","Cha","Chi"
    )

    fun isDeva(lang: AppLanguage) = lang != AppLanguage.ENGLISH && lang != AppLanguage.GERMAN

    fun navLabels(lang: AppLanguage): List<String> = when (lang) {
        AppLanguage.NEPALI, AppLanguage.HINDI, AppLanguage.SANSKRIT ->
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

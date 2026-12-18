# R8 Full Mode ProGuard Rules for Surya-Chandra Panchanga & Jyotisha Mahakosh
-optimizationpasses 5
-allowaccessmodification
-repackageclasses 'np.jyotisha.mahakosh.o'

# Preserve JNI native bridge methods and data classes
-keep class np.jyotisha.mahakosh.nativebridge.NativeAstroCore {
    native <methods>;
    public *;
}

-keepclassmembers class np.jyotisha.mahakosh.nativebridge.** {
    *;
}

# Strip debug logs in release
-assumenosideeffects class android.util.Log {
    public static boolean isLoggable(java.lang.String, int);
    public static int v(...);
    public static int d(...);
}

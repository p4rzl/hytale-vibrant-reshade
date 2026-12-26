        // Vibrant Visuals true Schlick Fresnel (fixes vanilla bentFresnel * fresnelReal = ~0.3% bug!).
        // Looking straight down sees cleanly to the seabed; grazing angles mirror trees, sky, and clouds!
        float vvCos = max(cosBentAngle, 0.0);
        float vvSchlick = 0.03 + 0.97 * pow(1.0 - vvCos, 3.6);
        float blendFactor = clamp(mix(0.14, 0.94, vvSchlick), 0.0, 0.94) * isHorizontalFaceValue * isCameraUnderValue;
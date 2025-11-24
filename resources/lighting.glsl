// Lighting fns (world-space)
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos);

// Directional Light
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir) {
    vec3 LightDir = normalize(-light.direction);

    // Decode albedo/specular from sRGB -> linear
    vec3 albedo  = srgb_to_linear(texture(material.diffusemap, Coord.xy).rgb);
    vec3 specmap = srgb_to_linear(texture(material.specularmap, Coord.xy).rgb);

    // diffuse term
    float NdotL  = max(dot(normal, LightDir), 0.0);

    // specular term (Blinn-Phong)
    vec3  H      = normalize(LightDir + viewdir);
    float NdotH  = max(dot(normal, H), 0.0);
    float Spec   = pow(NdotH, max(material.shininess, 1.0));

    // NOTE: light/material colors assumed already in linear space
    vec3 AmbientColor  = light.ambient  * albedo * material.ambient;
    vec3 DiffuseColor  = light.diffuse  * NdotL  * albedo * material.diffuse;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular;

    return AmbientColor + DiffuseColor + SpecularColor;
}

// Point Light
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos) {
    // Decode albedo/specular from sRGB -> linear
    vec3 albedo  = srgb_to_linear(texture(material.diffusemap, Coord.xy).rgb);
    vec3 specmap = srgb_to_linear(texture(material.specularmap, Coord.xy).rgb);

    vec3 L       = normalize(light.position - fragpos);

    // diffuse term
    float NdotL  = max(dot(normal, L), 0.0);

    // specular term (Blinn-Phong)
    vec3  H      = normalize(L + viewdir);
    float NdotH  = max(dot(normal, H), 0.0);
    float Spec   = pow(NdotH, max(material.shininess, 1.0));

    float dist   = length(light.position - fragpos);
    float atten  = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    // NOTE: light/material colors assumed already in linear space
    vec3 AmbientColor  = light.ambient  * albedo * material.ambient * atten;
    vec3 DiffuseColor  = light.diffuse  * NdotL  * albedo * material.diffuse * atten;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular * atten;

    return AmbientColor + DiffuseColor + SpecularColor;
}

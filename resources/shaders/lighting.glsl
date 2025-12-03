vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos);

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir) {
    vec3 LightDir = normalize(-light.direction);

    vec3 albedo  = texture(material.diffusemap, Coord.xy).rgb;
    vec3 specmap = texture(material.specularmap, Coord.xy).rgb;

    float NdotL  = max(dot(normal, LightDir), 0.0);

    vec3  H      = normalize(LightDir + viewdir);
    float NdotH  = max(dot(normal, H), 0.0);
    float Spec   = pow(NdotH, max(material.shininess, 1.0));

    vec3 AmbientColor  = light.ambient  * albedo * material.ambient;
    vec3 DiffuseColor  = light.diffuse  * NdotL  * albedo * material.diffuse;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular;

    return AmbientColor + DiffuseColor + SpecularColor;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos) {
    vec3 albedo  = texture(material.diffusemap, Coord.xy).rgb;
    vec3 specmap = texture(material.specularmap, Coord.xy).rgb;

    vec3 L       = normalize(light.position - fragpos);

    float NdotL  = max(dot(normal, L), 0.0);

    vec3  H      = normalize(L + viewdir);
    float NdotH  = max(dot(normal, H), 0.0);
    float Spec   = pow(NdotH, max(material.shininess, 1.0));

    float dist   = length(light.position - fragpos);
    float atten  = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    vec3 AmbientColor  = light.ambient  * albedo * material.ambient * atten;
    vec3 DiffuseColor  = light.diffuse  * NdotL  * albedo * material.diffuse * atten;
    vec3 SpecularColor = light.specular * Spec   * specmap * material.specular * atten;

    return AmbientColor + DiffuseColor + SpecularColor;
}

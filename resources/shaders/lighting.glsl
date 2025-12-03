vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewdir) {
    normal = normalize(normal);
    viewdir = normalize(viewdir);

    vec3 albedo = texture(material.diffusemap, Coord.xy).rgb;
    vec3 specmap = texture(material.specularmap, Coord.xy).rgb;

    vec3 L = normalize(-light.direction);
    float NdotL = max(dot(normal, L), 0.0);

    vec3 H = normalize(normalize(L) + viewdir);
    float NdotH = max(dot(normal, H), 0.0);

    float Spec = pow(NdotH, material.shininess * 0.5);

    vec3 Ambient = light.ambient * albedo * material.ambient;
    vec3 Diffuse = light.diffuse * NdotL * albedo * material.diffuse;

    vec3 Specular = light.specular * Spec * specmap * material.specular;

    return Ambient + Diffuse + Specular;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewdir, vec3 fragpos) {
    normal = normalize(normal);
    viewdir = normalize(viewdir);

    vec3 albedo = texture(material.diffusemap, Coord.xy).rgb;
    vec3 specmap = texture(material.specularmap, Coord.xy).rgb;

    vec3 L = normalize(light.position - fragpos);
    float NdotL = max(dot(normal, L), 0.0);

    vec3 H = normalize(normalize(L) + viewdir);
    float NdotH = max(dot(normal, H), 0.0);

    float Spec = pow(NdotH, material.shininess * 0.5);

    float dist = length(light.position - fragpos);
    float atten = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);

    vec3 Ambient = light.ambient * albedo * material.ambient * atten;
    vec3 Diffuse = light.diffuse * NdotL * albedo * material.diffuse * atten;

    vec3 Specular = light.specular * Spec * specmap * material.specular * atten;

    return Ambient + Diffuse + Specular;
}

#include "sdl2_njin.h"

#include "njin.c"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

//---------------------------------------------------------------------------------------------------
// fileops
//---------------------------------------------------------------------------------------------------
void platformReadFile(const char *file_path) {
    FILE *file_input;
    // file_input = fopen(file_path, "r");
    file_input = fopen(file_path, "r");
    assert(file_input);
    fseek(file_input, 0L, SEEK_END);
    u64 filesize = ftell(file_input);
    fseek(file_input, 0L, SEEK_SET);
    // printf("filesize = %lld\n", filesize);
    assert(filesize <= fops_buffer_size);
    if (file_input != NULL) {
        size_t newlen = fread(fops_buffer, sizeof(char), fops_buffer_size, file_input);
        if (ferror(file_input) != 0) {
            fputs("error reading file!", stderr);
        } else {
            fops_buffer[newlen++] = '\0';
        }
    }
    fclose(file_input);
}

//---------------------------------------------------------------------------------------------------
// rops
//---------------------------------------------------------------------------------------------------
#define error_string_create(error_string, error_string_buffer) { \
    const char* error_string = stringify(error_string); \
    u64 error_string_len = strlen(stringify(error_string)); \
    memcpy((error_string_buffer), stringify(error_string), error_string_len); \
}


GLenum ropsCheckError(const char *file, int line)
{
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR)
    {
        char error_buffer[128] = {0};
        switch (errorCode)
        {
            case GL_INVALID_ENUM: error_string_create(ROPS_GL_INVALID_ENUM, error_buffer); break;
            case GL_INVALID_VALUE: error_string_create(ROPS_GL_INVALID_VALUE, error_buffer); break;
            case GL_INVALID_OPERATION: error_string_create(ROPS_GL_INVALID_OPERATION, error_buffer); break;
            case GL_STACK_OVERFLOW: error_string_create(ROPS_GL_STACK_OVERFLOW, error_buffer); break;
            case GL_STACK_UNDERFLOW: error_string_create(ROPS_GL_STACK_UNDERFLOW, error_buffer); break;
            case GL_OUT_OF_MEMORY: error_string_create(ROPS_GL_OUT_OF_MEMORY, error_buffer); break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: error_string_create(ROPS_GL_INVALID_FRAMEBUFFER_OPERATION, error_buffer); break;
        }
        printf("RopsError: %s File: %s Line: %d\n", error_buffer, file, line);
    }
    return errorCode;
}


void GLAPIENTRY glDebugOutput(GLenum source, GLenum type, unsigned int id, GLenum severity, GLsizei length, const char *message, const void *userParam) {
    // ignore non-significant error/warning codes
    if(id == 131169 || id == 131185 || id == 131218 || id == 131204) return; 

    printf("---------------\n");
    printf("Debug message (%d):  %s \n", id, message);
    char error_buffer[256] = {0};

    switch (source)
    {
        case GL_DEBUG_SOURCE_API:             error_string_create(Source_API, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   error_string_create(Source_Window_System, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SOURCE_SHADER_COMPILER: error_string_create(Source_Shader_Compiler, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SOURCE_THIRD_PARTY:     error_string_create(Source_Third_Party, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SOURCE_APPLICATION:     error_string_create(Source_Application, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SOURCE_OTHER:           error_string_create(Source_Other, error_buffer); printf("%s\n", error_buffer); break;
    } printf("\n");

    switch (type)
    {
        case GL_DEBUG_TYPE_ERROR:               error_string_create(Type_Error, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: error_string_create(Type_Deprecated_Behaviour, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  error_string_create(Type_Undefined_Behaviour, error_buffer); printf("%s\n", error_buffer); break; 
        case GL_DEBUG_TYPE_PORTABILITY:         error_string_create(Type_Portability, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_TYPE_PERFORMANCE:         error_string_create(Type_Performance, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_TYPE_MARKER:              error_string_create(Type_Marker, error_buffer); printf("%s\n", error_buffer);break;
        case GL_DEBUG_TYPE_PUSH_GROUP:          error_string_create(Type_Push_Group, error_buffer); printf("%s\n", error_buffer);break;
        case GL_DEBUG_TYPE_POP_GROUP:           error_string_create(Type_Pop_Group, error_buffer); printf("%s\n", error_buffer);break;
        case GL_DEBUG_TYPE_OTHER:               error_string_create(Type_Other, error_buffer); printf("%s\n", error_buffer); break;
    } printf("\n");
    
    switch (severity)
    {
        case GL_DEBUG_SEVERITY_HIGH:         error_string_create(Severity_high, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SEVERITY_MEDIUM:       error_string_create(Severity_medium, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SEVERITY_LOW:          error_string_create(Severity_low, error_buffer); printf("%s\n", error_buffer); break;
        case GL_DEBUG_SEVERITY_NOTIFICATION: error_string_create(Severity_notification, error_buffer); printf("%s\n", error_buffer); break;
    } printf("\n");
    printf("\n");
}

#define ropsCheckError_() ropsCheckError(__FILE__, __LINE__)

//---------------------------------------------------------------------------------------------------
// main
//---------------------------------------------------------------------------------------------------
#define window_width_init 1280
#define window_height_init 720

SDL_DisplayMode display_mode;
SDL_Window *window = NULL;
bool end = false;

int main(int argc, char *argv[]) {
    /*
     * Initialises the SDL video subsystem (as well as the events subsystem).
     * Returns 0 on success or a negative error code on failure using SDL_GetError().
     */
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL failed to initialise: %s\n", SDL_GetError());
        return 1;
    }

    // INITIALIZEOPENGL
    //-------------------------------------------
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);

    display_mode.h = window_height_init;
    display_mode.w = window_width_init;

    // Creates a SDL window
    //-------------------------------------------
    window = SDL_CreateWindow("njin", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, display_mode.w, display_mode.h, SDL_WINDOW_OPENGL);

    // Checks if window has been created; if not, exits program
    //-------------------------------------------
    if (window == NULL) {
        fprintf(stderr, "SDL window failed to initialise: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_CreateContext(window);
    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        fprintf(stderr, "Failed to load GL: %s\n", SDL_GetError());
        return 1;
    }

    puts("OpenGL Loaded Successfully.");
    printf("Vendor: %s\n", glGetString(GL_VENDOR));
    printf("Renderer: %s\n", glGetString(GL_RENDERER));
    printf("Version: %s\n", glGetString(GL_VERSION));

    int flags; glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    if (flags & GL_CONTEXT_FLAG_DEBUG_BIT) {
        printf("GL Debug Mode Enabled!\n");
        glEnable(GL_DEBUG_OUTPUT);
        glDebugMessageCallback(glDebugOutput, NULL);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, NULL, GL_TRUE);
    }

    GameMemory gamememory = {0};
    GameClocks gameclocks = {0};
    gameclocks.DeltaTime = 0.01666f;
    GameInput gameinput = {0};

    while (!end) {
        gameclocks.TimeElapsed = SDL_GetTicks64();
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    end = true;
                    break;
                case SDL_KEYDOWN:
                    if (event.key.keysym.sym == SDLK_ESCAPE) {
                        end = true;
                    }
                    break;
                default:
                    break;
            }
        }
        gameUpdateAndRender(&gamememory, gameclocks, &gameinput);
        SDL_GL_SwapWindow(window);
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

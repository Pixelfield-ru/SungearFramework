//
// Created by stuka on 13.10.2026.
//

export module sgf.platform:glfw.glfw_errors;

import std;

export namespace sgf::platform
{
    enum class GLFWError
    {
        kCannotInitGLFW = 1,
        kCannotCreateWindow,
        kInvalidGamepadMappings
    };

    struct GLFWErrorCategory final : public std::error_category
    {
        [[nodiscard]] const char* name() const noexcept override { return "GLFW"; }

        [[nodiscard]] std::string message(int ev) const override
        {
            switch(static_cast<GLFWError>(ev))
            {
                case GLFWError::kCannotInitGLFW: return "Cannot init GLFW library.";
                case GLFWError::kCannotCreateWindow: return "Cannot create GLFW window.";
                case GLFWError::kInvalidGamepadMappings: return "Cannot import gamepad mappings.";
                default: return "Unknown error";
            }
        }
    };

    inline const std::error_category& glfw_error_category()
    {
        static const GLFWErrorCategory cat;
        return cat;
    }

    inline std::error_code make_error_code(GLFWError e) noexcept
    {
        return { static_cast<int>(e), glfw_error_category() };
    }
}

namespace std
{
    template<>
    struct is_error_code_enum<sgf::platform::GLFWError> : true_type {};
}

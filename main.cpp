#include <gtkmm.h>
#include <gtk4-layer-shell.h>
#include <gdk/gdkkeysyms.h>
#include <filesystem>
#include <iostream>
#include <string>
#include <getopt.h>
#include <giomm.h>

#include "logger.h"

namespace fs = std::filesystem;

std::string screenshotFileName;
const std::string home = getenv("HOME");

std::string replace_all_copy(std::string str, const std::string &from, const std::string &to)
{
    if (from.empty())
        return str;

    size_t start_pos = 0;
    // Find the first occurrence
    while ((start_pos = str.find(from, start_pos)) != std::string::npos)
    {
        // Apply the in-place replace on our local copy
        str.replace(start_pos, from.length(), to);

        // Advance the position past the replacement to avoid infinite loops
        // (especially important if 'to' contains 'from')
        start_pos += to.length();
    }
    return str;
}

class FullscreenOverlay : public Gtk::Window
{
public:
    FullscreenOverlay()
    {
        gtk_layer_init_for_window(gobj());
        gtk_layer_set_layer(gobj(), GTK_LAYER_SHELL_LAYER_TOP);
        gtk_layer_set_keyboard_mode(gobj(), GTK_LAYER_SHELL_KEYBOARD_MODE_EXCLUSIVE);

        for (auto edge : {GTK_LAYER_SHELL_EDGE_LEFT, GTK_LAYER_SHELL_EDGE_RIGHT,
                          GTK_LAYER_SHELL_EDGE_TOP, GTK_LAYER_SHELL_EDGE_BOTTOM})
        {
            gtk_layer_set_anchor(gobj(), edge, true);
        }

        gtk_layer_set_exclusive_zone(gobj(), -1);

        if (!fs::exists("/tmp/TurboShot"))
            fs::create_directory("/tmp/TurboShot");
        system("grim /tmp/TurboShot/screenshot.png");

        try
        {
            m_image = Gdk::Pixbuf::create_from_file("/tmp/TurboShot/screenshot.png");
            fs::remove("/tmp/TurboShot/screenshot.png");
        }
        catch (...)
        {
            Logger::error("Failed to load screenshot!");
        }

        m_drawing_area.set_draw_func(sigc::mem_fun(*this, &FullscreenOverlay::on_draw));
        set_child(m_drawing_area);

        auto drag = Gtk::GestureDrag::create();
        drag->signal_drag_begin().connect([this](double x, double y)
                                          {
            m_start_x = x; m_start_y = y;
            m_selecting = true; });
        drag->signal_drag_update().connect([this](double x, double y)
                                           {
                                               m_current_x = m_start_x + x;
                                               m_current_y = m_start_y + y;
                                               m_drawing_area.queue_draw(); // Tell GTK to repaint the box
                                           });
        drag->signal_drag_end().connect([this](double x, double y)
                                        {
            perform_crop();
            m_selecting = false; 

            this->hide(); 

            std::string satty_cmd = "satty --filename " + screenshotFileName +
                                   " --output-filename " + replace_all_copy(screenshotFileName, "TurboShot_Screenshot", "TurboShot_Annotated_Screenshot") +
                                   " --early-exit --copy-command : --focus-toggles-toolbars --disable-notifications " +
                                   " --save-after-copy --actions-on-enter save-to-file --actions-on-escape exit";
            launch_satty(satty_cmd); });
        m_drawing_area.add_controller(drag);

        auto controller = Gtk::EventControllerKey::create();
        controller->signal_key_pressed().connect(
            sigc::mem_fun(*this, &FullscreenOverlay::on_key_pressed), false);
        add_controller(controller);

        set_focusable(true);
    }

protected:
    void on_draw(const Cairo::RefPtr<Cairo::Context> &cr, int width, int height)
    {
        if (!m_image)
            return;

        Gdk::Cairo::set_source_pixbuf(cr, m_image, 0, 0);
        cr->paint();
        cr->set_source_rgba(0.0, 0.0, 0.0, 0.3);
        cr->paint();

        if (m_selecting)
        {
            double x = std::min(m_start_x, m_current_x);
            double y = std::min(m_start_y, m_current_y);
            double w = std::abs(m_current_x - m_start_x);
            double h = std::abs(m_current_y - m_start_y);

            cr->set_operator(Cairo::Context::Operator::CLEAR);
            cr->rectangle(x, y, w, h);
            cr->fill();

            cr->set_operator(Cairo::Context::Operator::OVER);
            Gdk::Cairo::set_source_pixbuf(cr, m_image, 0, 0);
            cr->rectangle(x, y, w, h);
            cr->fill();

            cr->set_source_rgb(1.0, 1.0, 1.0);
            cr->set_line_width(1.5);
            cr->rectangle(x, y, w, h);
            cr->stroke();
        }
    }

    void perform_crop()
    {
        int x = std::min(m_start_x, m_current_x);
        int y = std::min(m_start_y, m_current_y);
        int w = std::abs(m_current_x - m_start_x);
        int h = std::abs(m_current_y - m_start_y);

        if (w > 10 && h > 10)
        {
            m_image = Gdk::Pixbuf::create_subpixbuf(m_image, x, y, w, h);
            m_drawing_area.queue_draw();
            Logger::debug("Image cropped to: " + std::to_string(w) + "x" + std::to_string(h) + "px from coords <" + std::to_string(x) + "," + std::to_string(y) + ">");

            try
            {
                m_image->save(screenshotFileName, "png");
                Logger::success("Screenshot saved to: " + screenshotFileName);
                system(("wl-copy -t image/png < " + screenshotFileName).c_str());
                Logger::info("Screenshot copied to clipboard!");
                std::string notify = "notify-send -a 'TurboShot' -i '" + screenshotFileName +
                                     "' 'Screenshot Captured' 'Saved and copied to clipboard!'";

                system(notify.c_str());
            }
            catch (const Glib::FileError &ex)
            {
                Logger::error("Save failed: " + std::string(ex.what()));
            }
        }
    }

    void launch_satty(std::string cmd_str)
    {
        this->hide();

        try
        {
            auto argv = Glib::shell_parse_argv(cmd_str);
            auto subprocess = Gio::Subprocess::create(argv, Gio::Subprocess::Flags::NONE);

            auto app = Gtk::Application::get_default();
            app->hold();

            subprocess->wait_async([subprocess, app](Glib::RefPtr<Gio::AsyncResult> &res)
                                   {
            try {
                subprocess->wait_finish(res);
                
                if (subprocess->get_if_exited()) {
                    int status = subprocess->get_exit_status();
                    if (status == 0) {
                        std::string outputFileName = replace_all_copy(screenshotFileName, "TurboShot_Screenshot", "TurboShot_Annotated_Screenshot");
                        
                        std::filesystem::path p(outputFileName);
                        if (std::filesystem::exists(p) && std::filesystem::is_regular_file(p) && std::filesystem::file_size(p) > 0) {
                            Logger::success("Annotated screenshot saved to: " + outputFileName);
                            system(("wl-copy -t image/png < " + outputFileName).c_str());
                            Logger::info("Annotated screenshot copied to clipboard!");
                            std::string notify = "notify-send -a 'TurboShot' -i '" + outputFileName +
                                                 "' 'Screenshot Annotated' 'Saved and copied to clipboard!'";

                            system(notify.c_str());
                        } else {
                            Logger::warn("User pressed Escape or cancelled. No annotated screenshot created.");
                        }
                    } else {
                        Logger::warn("Satty process exited with status: " + std::to_string(status) + ". This is an unexpected behaviour");
                    }
                }
            } catch (const Glib::Error& e) {
                std::cerr << "Subprocess error: " << e.what() << std::endl;
            }

            app->release();
            app->quit(); });
        }
        catch (const Glib::Error &e)
        {
            std::cerr << "Failed to launch Satty: " << e.what() << std::endl;
            Gtk::Application::get_default()->quit();
        }
    }

    bool on_key_pressed(guint keyval, guint keycode, Gdk::ModifierType state)
    {
        if (keyval == GDK_KEY_Escape || keyval == GDK_KEY_Return)
        {
            close();
            return true;
        }
        return false;
    }

    Gtk::DrawingArea m_drawing_area;
    Glib::RefPtr<Gdk::Pixbuf> m_image;
    double m_start_x = 0, m_start_y = 0, m_current_x = 0, m_current_y = 0;
    bool m_selecting = false;
};

std::string get_timestamp_filename()
{
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);

    std::stringstream ss;
    // Format: TurboShot_Screenshot_YYYY-MM-DD_HH-MM-SS.png
    ss << "TurboShot_Screenshot_" << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d_%H-%M-%S") << ".png";
    return ss.str();
}

enum class CaptureMode
{
    AREA,
    FULLSCREEN,
    WINDOW
};
CaptureMode selectedMode = CaptureMode::AREA;

int main(int argc, char *argv[])
{
    // 1. Basic C++ flag parsing
    static struct option long_options[] = {
        {"fullscreen", no_argument, 0, 'f'},
        {"window", no_argument, 0, 'w'},
        {"area", no_argument, 0, 'a'},
        {0, 0, 0, 0}};

    int c;
    while ((c = getopt_long(argc, argv, "fwa", long_options, nullptr)) != -1)
    {
        switch (c)
        {
        case 'f':
            selectedMode = CaptureMode::FULLSCREEN;
            break;
        case 'w':
            selectedMode = CaptureMode::WINDOW;
            break;
        case 'a':
            selectedMode = CaptureMode::AREA;
            break;
        }
    }

    if (!fs::exists(home + "/Pictures/Screenshots/TurboShot") && !fs::is_directory(home + "/Pictures/Screenshots/TurboShot"))
        fs::create_directories(home + "/Pictures/Screenshots/TurboShot");

    screenshotFileName = home + "/Pictures/Screenshots/TurboShot/" + get_timestamp_filename();

    if (selectedMode == CaptureMode::FULLSCREEN)
    {
        system(("grim " + screenshotFileName).c_str());
        system(("wl-copy -t image/png < " + screenshotFileName).c_str());
        system(("notify-send -a 'TurboShot' -i '" + screenshotFileName +
                "' 'Screenshot Captured' 'Saved and copied to clipboard!'")
                   .c_str());

        std::string outputFileName = replace_all_copy(screenshotFileName, "TurboShot_Screenshot", "TurboShot_Annotated_Screenshot");

        std::string satty_cmd = "satty --filename " + screenshotFileName +
                               " --output-filename " + outputFileName +
                               " --early-exit --copy-command : --focus-toggles-toolbars --disable-notifications " +
                               " --save-after-copy --actions-on-enter save-to-file --actions-on-escape exit";
        system(satty_cmd.c_str());

        std::filesystem::path p(outputFileName);

        if (std::filesystem::exists(p) && std::filesystem::is_regular_file(p) && std::filesystem::file_size(p) > 0) {
            Logger::success("Screenshot saved to: " + outputFileName);
            system(("wl-copy -t image/png < " + outputFileName).c_str());
            Logger::info("Annotated screenshot copied to clipboard!");
            std::string notify = "notify-send -a 'TurboShot' -i '" + outputFileName +
                                 "' 'Screenshot Annotated' 'Saved and copied to clipboard!'";

            system(notify.c_str());
        } else {
            Logger::warn("User pressed Escape or cancelled. No annotated screenshot created.");
        }
            
        exit(0);
    }
    else if (selectedMode == CaptureMode::WINDOW)
    {
        system(("grim -g \"$(hyprctl activewindow -j | jq -r '.at[0],.at[1],.size[0],.size[1]' | paste -sd ' ' - | awk '{print $1 \",\" $2 \" \" $3 \"x\" $4}')\" " + screenshotFileName).c_str());
        system(("wl-copy -t image/png < " + screenshotFileName).c_str());
        system(("notify-send -a 'TurboShot' -i '" + screenshotFileName +
                "' 'Screenshot Captured' 'Saved and copied to clipboard!'")
                   .c_str());

        std::string outputFileName = replace_all_copy(screenshotFileName, "TurboShot_Screenshot", "TurboShot_Annotated_Screenshot");

        std::string satty_cmd = "satty --filename " + screenshotFileName +
                               " --output-filename " + outputFileName +
                               " --early-exit --copy-command : --focus-toggles-toolbars --disable-notifications " +
                               " --save-after-copy --actions-on-enter save-to-file --actions-on-escape exit";
        system(satty_cmd.c_str());

        std::filesystem::path p(outputFileName);

        if (std::filesystem::exists(p) && std::filesystem::is_regular_file(p) && std::filesystem::file_size(p) > 0) {
            Logger::success("Screenshot saved to: " + outputFileName);
            system(("wl-copy -t image/png < " + outputFileName).c_str());
            Logger::info("Annotated screenshot copied to clipboard!");
            std::string notify = "notify-send -a 'TurboShot' -i '" + outputFileName +
                                 "' 'Screenshot Annotated' 'Saved and copied to clipboard!'";

            system(notify.c_str());
        } else {
            Logger::warn("User pressed Escape or cancelled. No annotated screenshot created.");
        }
        exit(0);
    }

    auto app = Gtk::Application::create("com.justsomelazyfox.turboshot");
    return app->make_window_and_run<FullscreenOverlay>(argc, argv);
}
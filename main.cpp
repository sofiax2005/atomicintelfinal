#include <iostream>
#include <sstream>
#include "AttendanceSystem.h"
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/json_parser.hpp>

using boost::property_tree::ptree;

static std::string make_json_status(const std::string& status, const std::string& msg){
    ptree root;
    root.put("status", status);
    root.put("message", msg);
    std::ostringstream oss;
    boost::property_tree::write_json(oss, root);
    return oss.str();
}

int main() {
    AttendanceSystem system;

    httplib::Server svr;

    // POST /login  { "phone": "...", "password": "..." }
    svr.Post("/login", [&](const httplib::Request& req, httplib::Response& res){
        try{
            std::stringstream ss(req.body);
            ptree pt; boost::property_tree::read_json(ss, pt);
            std::string phone = pt.get<std::string>("phone");
            std::string password = pt.get<std::string>("password", "");
            std::unique_ptr<User> user(system.login(phone, password));
            if(user){
                res.status = 200;
                res.set_content(make_json_status("ok","login successful"), "application/json");
            }else{
                res.status = 401;
                res.set_content(make_json_status("error","invalid credentials"), "application/json");
            }
        }catch(const std::exception& e){
            res.status = 400;
            res.set_content(make_json_status("error", std::string("bad request: ")+e.what()), "application/json");
        }
    });

    // POST /mark  { "phone":"...", "password":"...", "lat":20.0, "lon":85.0 }
    svr.Post("/mark", [&](const httplib::Request& req, httplib::Response& res){
        try{
            std::stringstream ss(req.body);
            ptree pt; boost::property_tree::read_json(ss, pt);
            std::string phone = pt.get<std::string>("phone");
            std::string password = pt.get<std::string>("password", "");
            double lat = pt.get<double>("lat");
            double lon = pt.get<double>("lon");
            std::unique_ptr<User> user(system.login(phone, password));
            if(!user){
                res.status = 401;
                res.set_content(make_json_status("error","invalid credentials"), "application/json");
                return;
            }
            bool ok = system.markAttendance(user.get(), lat, lon);
            res.status = ok ? 200 : 400;
            res.set_content(make_json_status(ok?"ok":"error", ok?"attendance marked":"attendance blocked"), "application/json");
        }catch(const std::exception& e){
            res.status = 400;
            res.set_content(make_json_status("error", std::string("bad request: ")+e.what()), "application/json");
        }
    });

    // GET /report?userId=1  OR /report for all as preformatted string
    svr.Get("/report", [&](const httplib::Request& req, httplib::Response& res){
        try{
            int userId = -1;
            if(req.has_param("userId")){
                userId = std::stoi(req.get_param_value("userId"));
            }
            std::string out = system.getReports(userId);
            res.status = 200;
            res.set_content(out, "text/plain");
        }catch(const std::exception& e){
            res.status = 400;
            res.set_content(make_json_status("error", e.what()), "application/json");
        }
    });

// POST /calendar/manage
// { "phone": "+0987654321", "password": "teacherpass", "action": "add", "type": "holiday", "date": "2025-11-10" }
svr.Post("/calendar/manage", [&](const httplib::Request& req, httplib::Response& res) {
    try {
        std::stringstream ss(req.body);
        ptree pt;
        boost::property_tree::read_json(ss, pt);

        std::string phone = pt.get<std::string>("phone");
        std::string password = pt.get<std::string>("password", "");
        std::string action = pt.get<std::string>("action", "add");
        std::string type = pt.get<std::string>("type");
        std::string date = pt.get<std::string>("date");

        std::unique_ptr<User> user(system.login(phone, password));
        if (!user || user->getRole() != "Teacher") {
            res.status = 403;
            res.set_content(make_json_status("error", "Permission denied"), "application/json");
            return;
        }

        if (type == "holiday")
            system.getCalendar().addHoliday(date);
        else if (type == "working")
            system.getCalendar().addWorkingDay(date);
        else if (type == "extra")
            system.addExtraClass(date);
        else {
            res.status = 400;
            res.set_content(make_json_status("error", "Invalid calendar type"), "application/json");
            return;
        }

        res.status = 200;
        res.set_content(make_json_status("ok", "Calendar updated"), "application/json");

    } catch (const std::exception& e) {
        res.status = 400;
        res.set_content(make_json_status("error", e.what()), "application/json");
    }
});
// GET /calendar/view
svr.Get("/calendar/view", [&](const httplib::Request& req, httplib::Response& res) {
    std::ostringstream oss;
    oss << "Working Days:\n";
    for (const auto& d : system.getCalendar().getWorkingDays()) oss << "  " << d << "\n";
    oss << "\nHolidays:\n";
    for (const auto& d : system.getCalendar().getHolidays()) oss << "  " << d << "\n";
    oss << "\nExtra Classes:\n";
    for (const auto& d : system.getCalendar().getExtraClasses()) oss << "  " << d << "\n";
    res.set_content(oss.str(), "text/plain");
});

    std::cout << "[demo] HTTP server listening on http://localhost:8080\n"
                 "Endpoints: POST /login, POST /mark, GET /report\n";
    svr.listen("0.0.0.0", 8080);
    return 0;
}
// Programs on okal, as a program sees them.
import std;
import mcpplibs.mtest;
import mcpplibs.mtest.e2e;
import openkal.env;
using namespace mcpplibs::mtest;

child ends{"ends", [](std::vector<std::string>) { return 7; }};

UTest programs{"programs", [] {
                   "one is started, and its status is heard"_test = [] {
                       const auto end = e2e::run({.argv = child_command("ends", {})});
                       expect(fatal(end.started)) << end.err << end.line;
                       expect(eq(end.status, 7));
                   };
                   "the system has a name, and no loader has"_test = [] {
                       std::array<char, 16> name{};
                       expect(fatal(eq(kal_env_system(name.data(), name.size()), kal_intptr{4})));
                       expect(eq(std::string_view(name.data()), std::string_view("okal")));
                       expect(lt(kal_env_loader(name.data(), name.size()), kal_intptr{0}));
                   };
               }};

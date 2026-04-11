#include <boost/program_options.hpp>
#include <iostream>

#include "EnumCommandLineOption.h"

namespace po = boost::program_options;

ENUM_COMMAND_LINE_OPTION(MyTestOption,
    ValueA,
    ValueB,
    ValueC
)

int main(int argc, char* argv[]) {
    po::options_description desc("Allowed options");
    desc.add_options()
        ("help", "produce help message")
        ("option", po::value<MyTestOption::Option>()->required(), "option")
    ;

    po::variables_map vm;
    po::store(po::parse_command_line(argc, argv, desc), vm);
    po::notify(vm);

    std::cout << MyTestOption::toString(vm.at("option").as<MyTestOption::Option>()) << std::endl;
}
# enum-cli-option

I like python's argparse, which allows you create a command line option that selects from a set of choices. For example,

```
import argparse

parser = argparse.ArgumentParser()
parser.add_argument("--my-option", choices=["choiceA", "choiceB", "choiceC"])
args = parser.parse_args()
```

In C++, I tend to use boost program_options for parsing command line options. But it doesn't have anything immediately similar to this. I would like if there was a way for program_options to limit your selection to the values of some enum. That's what this snippet does.

Yes, python returns strings, not enums. But I feel like that's more because of python's design and how enums aren't the default. Using enums instead of strings feels more C++ to me.
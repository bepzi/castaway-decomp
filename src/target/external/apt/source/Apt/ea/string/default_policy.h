#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_EA_STRING_DEFAULT_POLICY_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_EA_STRING_DEFAULT_POLICY_H

namespace EA
{
    namespace String
    {
        struct DefaultPolicy
        {
            static void Assert(bool, const char*) {}
            template <class InputIterator, class OutputIterator>
            static OutputIterator Move(InputIterator first, InputIterator last, OutputIterator dest)
            {
                int n = last - first;
                dest += n;
                --dest;
                --last;
                while (n--)
                {
                    *dest = *last;
                    --last;
                    --dest;
                }
                return dest;
            }
        };
    } // namespace String
} // namespace EA

#endif

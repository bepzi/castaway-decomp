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
            static OutputIterator Move(InputIterator srcBegin, InputIterator srcEnd, OutputIterator dstBegin)
            {
                int distance = srcEnd - srcBegin;
                dstBegin += distance;
                --dstBegin;
                --srcEnd;
                while (distance--)
                {
                    *dstBegin = *srcEnd;
                    --srcEnd;
                    --dstBegin;
                }
                return dstBegin;
            }
        };
    } // namespace String
} // namespace EA

#endif

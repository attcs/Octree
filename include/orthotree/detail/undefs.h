/*
MIT License

Copyright (c) 2021 Attila Csikós

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#undef ORTHOTREE_LOOPIVDEP
#undef ORTHOTREE_FORCEINLINE
#undef ORTHOTREE_EXEC_POL_DEF
#undef ORTHOTREE_EXEC_POL_PAR_DEF
#undef ORTHOTREE_EXEC_POL_ADD
#undef ORTHOTREE_UNREACHABLE
#undef ORTHOTREE_BMI2_PDEP_AVAILABLE
#undef ORTHOTREE_DEPENDENT_TYPES
#ifdef ORTHOTREE_CRASH_UNDEF
#undef ORTHOTREE_CRASH_UNDEF
#undef ORTHOTREE_CRASH
#endif // ORTHOTREE_CRASH_UNDEF
#ifdef ORTHOTREE_CRASH_IF_UNDEF
#undef ORTHOTREE_CRASH_IF_UNDEF
#undef ORTHOTREE_CRASH_IF
#endif // ORTHOTREE_CRASH_IF_UNDEF

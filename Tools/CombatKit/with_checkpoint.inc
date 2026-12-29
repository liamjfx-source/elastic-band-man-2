// With #117 contact.patch keep its actual wind-up and dodge branch.
// Use this once in place of the raw incoming damage subtraction.
// A dodge (zero) stays zero. Recovery follows immediately as before.
Bands = FMath::Max(0, Bands - EBMKit::Worn(*this).Protect(Incoming,EBMKit::Contact(*N)));
